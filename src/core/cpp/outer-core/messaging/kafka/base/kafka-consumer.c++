/// -*- c++ -*-
//==============================================================================
/// @file kafka-consumer.c++
/// @brief Wrapper for Kafka consumer
/// @author Tor Slettnes
//==============================================================================

#include "kafka-consumer.h++"
#include "logging/logging.h++"
#include "chrono/date-time.h++"
#include "status/exceptions.h++"

namespace cc::kafka
{
    const auto SETTING_SHUTDOWN_TIMEOUT = "shutdown timeout";
    const auto DEFAULT_SHUTDOWN_TIMEOUT = 2.0;

    ConsumerBase::ConsumerBase(const std::string &profile_name,
                               const core::types::KeyValueMap &settings,
                               const std::string &client_id,
                               const std::optional<std::string> &group_id,
                               const std::optional<std::string> &reset_policy)
        : Super("Consumer", profile_name, settings),
          consumer_handle_(nullptr),
          shutdown_timeout_(
              this->setting(SETTING_SHUTDOWN_TIMEOUT, DEFAULT_SHUTDOWN_TIMEOUT)
                  .as_duration()),
          keep_consuming_(false),
          reset_policy_(reset_policy)
    {
        this->init_consumer_properties(client_id, group_id);
    }

    ConsumerBase::~ConsumerBase()
    {
        this->shutdown();
        if (this->consumer_handle_)
        {
            delete this->consumer_handle_;
            this->consumer_handle_ = nullptr;
        }
    }

    void ConsumerBase::initialize()
    {
        Super::initialize();
        this->init_handle();
    }

    void ConsumerBase::deinitialize()
    {
        this->stop_consuming();
        Super::deinitialize();
    }

    void ConsumerBase::init_consumer_properties(
        const std::string &client_id,
        const std::optional<std::string> &group_id)
    {
        this->set_config("client.id", client_id);
        if (group_id || !this->get_config("group.id"))
        {
            this->set_config("group.id", group_id.value_or(client_id));
        }
    }

    void ConsumerBase::init_handle()
    {
        std::string error_string;
        logf_debug("%s: Creating with global properties: %s", *this, this->get_config());
        if (RdKafka::KafkaConsumer *consumer = RdKafka::KafkaConsumer::create(
                this->conf(),
                error_string))
        {
            this->consumer_handle_ = consumer;
        }
        else
        {
            throw core::exception::Unavailable(
                "Failed to create Kafka consumer: " + error_string);
        }
    }

    RdKafka::KafkaConsumer *ConsumerBase::handle()
    {
        if (!this->consumer_handle_)
        {
            this->init_handle();
        }

        return this->consumer_handle_;
    }

    void ConsumerBase::subscribe(
        const std::vector<std::string> &topics)
    {
        this->add_topics(topics, this->topic_settings());

        RdKafka::ErrorCode error_code = this->handle()->subscribe(topics);

        this->check(
            error_code,
            {
                {"profile", this->profile_name()},
                {"topics", core::types::ValueList::create_shared_from(topics)},
            });

        this->start_consuming();
    }

    void ConsumerBase::clear_subscriptions()
    {
        this->stop_consuming();
        this->handle()->unsubscribe();
    }

    void ConsumerBase::start_consuming()
    {
        if (!this->consumer_thread_.joinable())
        {
            logf_info("%s: starting consumer thread", *this);
            this->keep_consuming_ = true;
            this->consumer_thread_ = std::thread(&This::consume_worker, this);
        }
    }

    void ConsumerBase::stop_consuming()
    {
        if (this->consumer_thread_.joinable())
        {
            logf_info("%s: stopping consumer thread", *this);
            this->keep_consuming_ = false;
            this->consumer_thread_.join();
        }
    }

    void ConsumerBase::consume_worker()
    {
        while (this->keep_consuming_)
        {
            if (RdKafka::Message *message = this->handle()->consume(
                    core::dt::to_milliseconds(this->shutdown_timeout_)))
            {
                switch (message->err())
                {
                case RdKafka::ErrorCode::ERR_NO_ERROR:
                    this->handle_kafka_message(message);
                    break;

                case RdKafka::ErrorCode::ERR__TIMED_OUT:
                case RdKafka::ErrorCode::ERR__MSG_TIMED_OUT:
                    break;

                default:
                    logf_error(
                        "%s: Kafka error %d: %s",
                        *this,
                        message->err(),
                        RdKafka::err2str(message->err()));
                    break;
                }

                delete message;
            }
        }
    }

    void ConsumerBase::handle_kafka_message(RdKafka::Message *message)
    {
        this->try_handle_message(
            core::dt::ms_to_timepoint(message->timestamp().timestamp),
            message->topic_name(),
            message->key() ? *message->key() : "",
            this->extract_headers(message->headers()),
            core::types::ByteVector::from_pointer(
                message->payload(),
                message->len()));
    }

    void ConsumerBase::try_handle_message(
        const core::dt::TimePoint &tp,
        const std::string &topic,
        const std::string &key,
        const HeaderMap &header,
        const core::types::ByteVector &payload)
    {
        try
        {
            this->handle_message(tp, topic, key, header, payload);
        }
        catch (...)
        {
            logf_error(
                "%s: caught exception while handling Kafka message on topic %r: %s",
                *this,
                topic,
                std::current_exception());

            logf_info(
                "%s: Kafka message details related to the above exception: "
                "topic=%r, key=%r, timepoint=%s, header=%r, size=%d, payload: %s",
                *this,
                topic,
                key,
                tp,
                header,
                payload.size(),
                payload.to_hex(false, 2, 20));
        }
    }

    void ConsumerBase::set_consumer_key(const std::optional<std::string> &key)
    {
        this->consumer_key_ = key;
    }

    const std::optional<std::string> &ConsumerBase::consumer_key() const
    {
        return this->consumer_key_;
    }

    core::types::KeyValueMap ConsumerBase::topic_settings() const
    {
        core::types::KeyValueMap settings;
        if (this->reset_policy_)
        {
            settings.insert_or_assign(
                "auto.offset.reset",
                this->reset_policy_.value());
        }
        return settings;
    }

    Endpoint::HeaderMap ConsumerBase::extract_headers(
        const RdKafka::Headers *headers) const
    {
        HeaderMap header_map;
        if (headers)
        {
            for (const RdKafka::Headers::Header &header : headers->get_all())
            {
                header_map.try_emplace(
                    header.key(),
                    header.value_string(),
                    header.value_size());
            }
        }
        return header_map;
    }

    void ConsumerBase::shutdown()
    {
        this->keep_consuming_ = false;

        if (this->consumer_handle_)
        {
            this->consumer_handle_->close();
        }

        this->stop_consuming();
    }
}  // namespace cc::kafka

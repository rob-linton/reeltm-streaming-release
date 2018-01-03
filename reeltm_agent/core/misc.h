//
// Created by rob on 21/12/17.
//

#ifndef REELTM_AGENT_MISC_H
#define REELTM_AGENT_MISC_H

#include "core_include.h"

namespace reeltm_core {

    class misc {

    public:

        // display messages?
        bool c_show_output;
        bool c_show_input;
        bool c_fastcgi;

        // generic structure to hold a name, value pair
        struct t_generic_key_value {
            t_name			key;
            long			value;
        };

        // generic t_name container
        struct t_generic_t_name {
            t_name		value;
        };

        // generic t_name container
        struct t_generic_long {
            long		value;
        };

        // generic t_name container
        struct t_generic_float {
            float		value;
        };

        // constructors
        misc();
        virtual ~misc();

        // remove white space
        void remove_whitespace(std::string &s);

        // void start
        void timer_start();

        long timer_stop();

        static void log_error(const char msg[200], int error_number, bool throw_error);

        static void log_error(const char msg[200], long value, int error_number,  bool throw_error);

        static void log_error(const char msg[200], std::string value, int error_number,  bool throw_error);

        // calculate a hash bucket
        long calculate_hash_bucket(long in_value, long total_buckets, long start_bucket, long increment, long start_value);

        // print a test string
        void show_test(const char *msg, const char *s2);
        void show_test(const char *msg, const char *s1, const char *s2);
        void show_test(const char *msg, long l1, long l2);
        void show_test(const char *msg, int b1);

        void show_test(const char *msg, long value1, const char *unit1);
        void show_test(std::string msg, long value1, std::string unit1);
        static void show_test_static(const char *msg, long value1, const char *unit1);
        static void show_test_static(const char *msg);

        // show a timer message
        void show_timer(const char *msg, long tick);

        // show a message

        void show_outmsg(const char *msg);
        static void show_outmsg_static(const char *msg);
        void show_error(const char *msg, std::vector<std::string>& tokens);
        void show_error(const char *msg, int fd_error, std::vector<std::string>& tokens);
        void show_error(const char *msg);

        // get the number of microseconds sine the beginning of epoch
        static long get_secs_since_epoch();
        long get_millisecs_since_epoch();
        long get_usecs_since_epoch();
        std::string format_internet_time(time_t timestamp);
        std::string format_ical_time(time_t timestamp);

        std::string format_timestamp_to_day(time_t timestamp);

        // my timeval type
        typedef timeval fd_timeval;

        fd_timeval c_timeval;

        // pass a pointer to a timeval structure and settick will populate it
        static void set_tick(fd_timeval *p_tp);

        // pass in an exising timeval structure and this will return the number of microseconds sice it was last set
        static long get_tick(fd_timeval *p_tp);

        t_generic_long convert_atoi(std::string in_str);
        t_generic_long convert_atoi(reeltm_core::t_name in_str);
        t_generic_t_name convert_itoa(long in_num);
        t_generic_float convert_atof(std::string in_str);


        void show_usage(std::vector<std::string>& tokens, const char *msg);

        bool static requires_endian_conversion();
    };
};


#endif //REELTM_AGENT_MISC_H

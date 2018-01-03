//
// Created by rob on 21/12/17.
//

#include "misc.h"

namespace reeltm_core {

    // constructors
    misc::misc()
    {
        c_show_output = true;
        c_show_input = true;
        c_fastcgi = false;


        // start the timer when the class is created
        timer_start();
    };
    // ----------------------------------------------------------------------------------------------------
    misc::~misc()
    {
    };
    // ----------------------------------------------------------------------------------------------------
    void misc::remove_whitespace(std::string &s)
    {
        const char* const whitespace = " \t\r\n\v\f";

        s.erase(s.find_last_not_of(whitespace) + 1);
    };
    // ----------------------------------------------------------------------------------------------------
    void misc::timer_start()
    {
        set_tick(&c_timeval);
    };

    // ----------------------------------------------------------------------------------------------------
    long misc::timer_stop()
    {
        return get_tick(&c_timeval);
    };

    // ----------------------------------------------------------------------------------------------------
    void misc::set_tick(fd_timeval *p_tp)
    {
        //timezone *tz;
        gettimeofday(p_tp, NULL);
    };
    // ----------------------------------------------------------------------------------------------------
    long misc::get_secs_since_epoch()
    {
        long secs;
        long usecs;
        long total;

        fd_timeval p_tp2;
        gettimeofday(&p_tp2, NULL);

        secs = p_tp2.tv_sec;
        usecs = p_tp2.tv_usec;

        total = (secs * 1000000) + usecs;

        return total / 1000000;

    }
    // ----------------------------------------------------------------------------------------------------
    long misc::get_millisecs_since_epoch()
    {
        long secs;
        long usecs;
        long total;

        fd_timeval p_tp2;
        gettimeofday(&p_tp2, NULL);

        secs = p_tp2.tv_sec;
        usecs = p_tp2.tv_usec;

        total = (secs * 1000000) + usecs;

        return total / 1000;

    }
    // ----------------------------------------------------------------------------------------------------
    long misc::get_usecs_since_epoch()
    {
        long secs;
        long usecs;
        long total;

        fd_timeval p_tp2;
        gettimeofday(&p_tp2, NULL);

        secs = p_tp2.tv_sec;
        usecs = p_tp2.tv_usec;

        total = (secs * 1000000) + usecs;

        return total;

    }
    // ----------------------------------------------------------------------------------------------------
    std::string misc::format_internet_time(time_t timestamp)
    {
        char buffer[35];

        struct tm * timeinfo;
        std::string s_buf;

        memset(buffer, 0, sizeof(buffer));

        timeinfo = gmtime ( &timestamp );
        strftime (buffer,35,"%a, %d %b %Y %H:%M:%S %Z",timeinfo);

        s_buf.append(buffer, 29);

        return s_buf;

    };
    // ----------------------------------------------------------------------------------------------------
    std::string misc::format_timestamp_to_day(time_t timestamp)
    {
        char buffer[35];

        struct tm * timeinfo;
        std::string s_buf;

        memset(buffer, 0, sizeof(buffer));

        timeinfo = gmtime ( &timestamp );
        strftime (buffer,35,"%d%m%Y",timeinfo);

        s_buf.append(buffer);

        return s_buf;

    };

    // ----------------------------------------------------------------------------------------------------
    std::string misc::format_ical_time(time_t timestamp)
    {
        //19960401T033000Z

        char buffer[20];

        struct tm * timeinfo;
        std::string s_buf;

        memset(buffer, 0, sizeof(buffer));

        timeinfo = gmtime ( &timestamp );
        strftime (buffer,20,"%Y%m%dT%H%M%SZ",timeinfo);

        s_buf.append(buffer, 16);

        return s_buf;

    };
    // ----------------------------------------------------------------------------------------------------
    // pass in an exising timeval structure and this will return the number of milliseconds sice it was last set
    long misc::get_tick(fd_timeval *p_tp)
    {
        long secs;
        long usecs;
        long total;

        fd_timeval p_tp2;
        gettimeofday(&p_tp2, NULL);

        secs = p_tp2.tv_sec - p_tp->tv_sec;
        usecs = p_tp2.tv_usec - p_tp->tv_usec;

        total = (secs * 1000000) + usecs;

        // milliseconds
        //return total / 1000;

        // microseconds
        return total;

    };

    // ----------------------------------------------------------------------------------------------------
    void misc::log_error(const char msg[200], int error_number, bool throw_error)
    {
        // log the error here
        if (throw_error)
        {
            std::cout << "*** ERROR: " << msg << " [" << error_number << "] ***\n";
            std::cout.flush();

            // now throw it
            if (throw_error) throw error_number;
        }
        else
        {
            std::cout << "*** WARNING: " << msg << " [" << error_number << "] ***\n";
            std::cout.flush();
        }
    };

    // ----------------------------------------------------------------------------------------------------
    void misc::log_error(const char msg[200], long value, int error_number,  bool throw_error)
    {
        //std::stringstream ss_buf;

        // call the log error function  <-- *** this needs to be implemented
        // *** save the long value somewhere

        std::cout << "*** MSG : " << value;

        log_error(msg, error_number, throw_error);

    };
    // ----------------------------------------------------------------------------------------------------
    void misc::log_error(const char msg[200], std::string value, int error_number,  bool throw_error)
    {

        //std::stringstream ss_buf;

        // call the log error function  <-- *** this needs to be implemented
        // *** save the string value somewhere ***

        std::cout << "*** MSG  : " << value;

        log_error(msg, error_number, throw_error);

    };

    // ----------------------------------------------------------------------------------------------------
    long misc::calculate_hash_bucket(long in_value, long total_buckets, long start_bucket, long increment, long start_value)
    {
        long max_value;
        long bucket_id;
        long last_bucket_id;
        long first_bucket_id;

        // first we work out if it is in the last bucket
        max_value = start_value + (increment * total_buckets);

        // last bucket
        if (in_value >= max_value)
        {
            last_bucket_id = start_bucket + total_buckets;

            return last_bucket_id;
        };

        // first bucket
        if (in_value <= start_value)
        {
            first_bucket_id = start_bucket;

            return first_bucket_id;
        };


        // get the bucket id
        bucket_id = ((in_value - start_value) / increment) + start_bucket;

        return bucket_id;
    };

    // ----------------------------------------------------------------------------------------------------
    void misc::show_test(const char *msg, const char *s1, const char *s2)
    {

        std::stringstream ss_buf;
        std::stringstream ss_buf2;
        std::stringstream ss_buf3;
        char buf[1000] = "";
        bool showerror = false;

        // fill up the buffer
        ss_buf << "  " << msg << FD_CORE_60_SPACE;

        if (strcmp(s1, s2) == 0)
        {
            ss_buf2 << "[PASS]";
        }
        else {
            ss_buf2 << "[***FAIL***]";
            ss_buf3 << "   -> " << s1 << " != " << s2;
            showerror = true;

        }

        // put in the first 60 chars
        ss_buf.str().copy(buf, FD_CORE_PAD,0);

        // append the last bit
        strcat(buf, ss_buf2.str().c_str());

        // output the result
        show_outmsg(buf);

        // show the error values
        if (showerror) reeltm_core::misc::show_outmsg(ss_buf3.str().c_str());


    };
    // ----------------------------------------------------------------------------------------------------
    void misc::show_test(const char *msg, const char *s2)
    {

        std::stringstream ss_buf;
        std::stringstream ss_buf2;
        std::stringstream ss_buf3;
        char buf[1000] = "";
        bool showerror = false;

        // fill up the buffer
        ss_buf << "  " << msg << FD_CORE_60_SPACE;

        // add the bit on the end
        ss_buf2 << "["<< s2 << "]";

        // put in the first 60 chars
        ss_buf.str().copy(buf, FD_CORE_PAD,0);

        // append the last bit
        strcat(buf, ss_buf2.str().c_str());

        // output the result
        show_outmsg(buf);

        // show the error values
        if (showerror) reeltm_core::misc::show_outmsg(ss_buf3.str().c_str());


    };

    // ----------------------------------------------------------------------------------------------------
    void misc::show_test(const char *msg, long l1, long l2)
    {
        std::stringstream ss_buf;
        std::stringstream ss_buf2;
        std::stringstream ss_buf3;
        char buf[1000] = "";
        bool showerror = false;

        // fill up the buffer
        ss_buf << "  " << msg << FD_CORE_60_SPACE;

        if (l1 == l2)
        {
            ss_buf2 << "[PASS]";
        }
        else {
            ss_buf2 << "[***FAIL***]";
            ss_buf3 << "   -> " << l1 << " != " << l2;
            showerror = true;
        }

        // put in the first 60 chars
        ss_buf.str().copy(buf, FD_CORE_PAD,0);

        // append the last bit
        strcat(buf, ss_buf2.str().c_str());

        // output the result
        reeltm_core::misc::show_outmsg(buf);

        // show the error values
        if (showerror) reeltm_core::misc::show_outmsg(ss_buf3.str().c_str());

    };

    // ----------------------------------------------------------------------------------------------------
    void misc::show_test(const char *msg, int b1)
    {
        std::stringstream ss_buf;
        std::stringstream ss_buf2;
        std::stringstream ss_buf3;
        char buf[1000] = "";
        bool showerror = false;

        // fill up the buffer
        ss_buf << "  " << msg << FD_CORE_60_SPACE;

        if (b1 == 0)
        {
            ss_buf2 << "[PASS]";
        }
        else {
            ss_buf2 << "[***FAIL***]";
            ss_buf3 << "   -> " << b1;
            showerror = true;
        }

        // put in the first 60 chars
        ss_buf.str().copy(buf, FD_CORE_PAD,0);

        // append the last bit
        strcat(buf, ss_buf2.str().c_str());

        // output the result
        show_outmsg(buf);

        // show the error values
        if (showerror) show_outmsg(ss_buf3.str().c_str());

    };
    // ----------------------------------------------------------------------------------------------------
    void misc::show_test_static(const char *msg, long value1, const char *unit1)
    {
        std::stringstream ss_buf;
        std::stringstream ss_buf2;
        char buf[1000] = "";

        // fill up the buffer
        ss_buf << "  " << msg << FD_CORE_60_SPACE;

        // fill up the tail
        ss_buf2 << "[" << value1 << " " << unit1 << "]";

        // put in the first 60 chars
        ss_buf.str().copy(buf, FD_CORE_PAD,0);

        // append the last bit
        strcat(buf, ss_buf2.str().c_str());

        // output the result
        show_outmsg_static(buf);

    };

    // ----------------------------------------------------------------------------------------------------
    // ----------------------------------------------------------------------------------------------------
    void misc::show_test_static(const char *msg)
    {
        std::stringstream ss_buf;
        std::stringstream ss_buf2;
        char buf[1000] = "";

        // fill up the buffer
        ss_buf << "  " << msg << FD_CORE_60_SPACE;

        // fill up the tail
        //ss_buf2 << "[" << value1 << " " << unit1 << "]";

        // put in the first 60 chars
        ss_buf.str().copy(buf, FD_CORE_PAD,0);

        // append the last bit
        strcat(buf, ss_buf2.str().c_str());

        // output the result
        show_outmsg_static(buf);

    };

    // ----------------------------------------------------------------------------------------------------
    void misc::show_test(std::string msg, long value1, std::string unit1)
    {
        std::stringstream ss_buf;
        std::stringstream ss_buf2;
        char buf[1000] = "";

        // fill up the buffer
        ss_buf << "  " << msg << FD_CORE_60_SPACE;

        // fill up the tail
        ss_buf2 << "[" << value1 << " " << unit1 << "]";

        // put in the first 60 chars
        ss_buf.str().copy(buf, FD_CORE_PAD,0);

        // append the last bit
        strcat(buf, ss_buf2.str().c_str());

        // output the result
        show_outmsg(buf);

    };
    // ----------------------------------------------------------------------------------------------------
    void misc::show_test(const char *msg, long value1, const char *unit1)
    {
        std::stringstream ss_buf;
        std::stringstream ss_buf2;
        char buf[1000] = "";

        // fill up the buffer
        ss_buf << "  " << msg << FD_CORE_60_SPACE;

        // fill up the tail
        ss_buf2 << "[" << value1 << " " << unit1 << "]";

        // put in the first 60 chars
        ss_buf.str().copy(buf, FD_CORE_PAD,0);

        // append the last bit
        strcat(buf, ss_buf2.str().c_str());

        // output the result
        show_outmsg(buf);

    };

    // ----------------------------------------------------------------------------------------------------
    void misc::show_timer(const char *msg, long tick)
    {
        std::stringstream ss_buf;
        std::stringstream ss_buf2;
        char buf[1000] = "";

        // fill up the buffer
        ss_buf << "  " << msg << FD_CORE_60_LINE;

        // fill up the tail
        ss_buf2 << "[" << tick << " us]";

        // put in the first 60 chars
        ss_buf.str().copy(buf, FD_CORE_PAD,0);

        // append the last bit
        strcat(buf, ss_buf2.str().c_str());

        // output the result
        show_outmsg(buf);

    };

    // ----------------------------------------------------------------------------------------------------


    // ----------------------------------------------------------------------------------------------------
    void misc::show_outmsg_static(const char *msg)
    {
        std::stringstream ss_buf;

        time_t rawtime;
        struct tm * timeinfo;
        char buffer [80];
        long timestamp;
        std::string thread;

        time ( &rawtime );
        timeinfo = localtime ( &rawtime );

        strftime (buffer,80,"%Y%m%d:%H%M%S",timeinfo);

        timestamp = 0;


        std::string s_buf = "00000";

        s_buf = s_buf.substr(0, 5 - thread.size());
        s_buf.append(thread);

        std::cout << FD_VER << ":" << buffer << ":" << s_buf << ":" << msg << "\n";
        std::cout.flush();


    };
    // ----------------------------------------------------------------------------------------------------
    void misc::show_outmsg(const char *msg)
    {
        std::stringstream ss_buf;

        ss_buf << "<pre>" << msg << "</pre>";

        time_t rawtime;
        struct tm * timeinfo;
        char buffer [80];
        long timestamp;
        std::string thread;

        time ( &rawtime );
        timeinfo = localtime ( &rawtime );

        strftime (buffer,80,"%Y%m%d:%H%M%S",timeinfo);

        //std::string thread = convert_itoa(c_thread).value;
        timestamp = timer_stop();

        thread = convert_itoa(getpid()).value;

        std::string s_buf = "00000";

        s_buf = s_buf.substr(0, 5 - thread.size());
        s_buf.append(thread);

        std::cout << FD_VER << ":" << buffer << ":" << s_buf << ":" << msg << "\n";
        std::cout.flush();


    };
    // ----------------------------------------------------------------------------------------------------
    void misc::show_error(const char *msg)
    {
        char buf[2000] = "*** ERROR: ";
        std::stringstream ss_buf;

        ss_buf << "-1" << " ";

        strcat(buf, ss_buf.str().c_str());
        strncat(buf, msg, FD_CORE_PAD);

        //std::cout << buf << "\n";

        // display a message on usage
        show_outmsg(buf);


    };
    // ----------------------------------------------------------------------------------------------------
    void misc::show_error(const char *msg, int fd_error, std::vector<std::string>& tokens)
    {
        char buf[2000] = "*** ERROR: ";
        std::stringstream ss_buf;

        ss_buf << fd_error << " ";

        strcat(buf, ss_buf.str().c_str());
        strncat(buf, msg, FD_CORE_PAD);

        //std::cout << buf << "\n";

        // display a message on usage
        show_outmsg(buf);

        // now show the tokens
        strcpy(buf, "TOKENS: ");

        for (unsigned int i = 0; i < tokens.size(); i++)
        {
            strcat(buf, tokens.at(i).c_str());
            strcat(buf, " ");
        } ;

        show_outmsg(buf);

    };
    // ----------------------------------------------------------------------------------------------------
    void misc::show_error(const char *msg, std::vector<std::string>& tokens)
    {
        show_error(msg, -1, tokens);
    };
    // ----------------------------------------------------------------------------------------------------
    misc::t_generic_long misc::convert_atoi(std::string in_str)
    {
        t_generic_long my_long;

        my_long.value = atol(in_str.c_str());

        return my_long;
    };
    // ----------------------------------------------------------------------------------------------------
    misc::t_generic_float misc::convert_atof(std::string in_str)
    {
        t_generic_float my_float;

        my_float.value = atof(in_str.c_str());

        return my_float;
    };
    // ----------------------------------------------------------------------------------------------------
    misc::t_generic_long misc::convert_atoi(reeltm_core::t_name in_str)
    {
        t_generic_long my_long;

        my_long.value = atol(in_str);

        return my_long;
    };
    // ----------------------------------------------------------------------------------------------------
    misc::t_generic_t_name misc::convert_itoa(long in_num)
    {
        t_generic_t_name my_t_name;
        std::stringstream ss_buf;

        ss_buf << in_num;

        ss_buf >> my_t_name.value;

        return my_t_name;
    };
    // ----------------------------------------------------------------------------------------------------
    // ----------------------------------------------------------------------------------------------------
    void misc::show_usage(std::vector<std::string>& tokens, const char *msg)
    {
        char buf[1000];

        memset(buf, 0, 1000);

        strcat(buf, "USAGE:  ");
        strcat(buf, msg);

        // display a message on usage
        show_outmsg(buf);

        // now show the tokens
        strcpy(buf, "TOKENS: ");

        for (unsigned int i = 0; i < tokens.size(); i++)
        {
            strcat(buf, tokens.at(i).c_str());
            strcat(buf, " ");
        } ;

        show_outmsg(buf);

    };
    // ----------------------------------------------------------------------------------------------------
    bool misc::requires_endian_conversion()
    {
        uint16_t i_test = 1;

        uint16_t i_test_reversed = htons(i_test);

        if (i_test != i_test_reversed)
            return true;
        else
            return false;
    }
    // ----------------------------------------------------------------------------------------------------
};
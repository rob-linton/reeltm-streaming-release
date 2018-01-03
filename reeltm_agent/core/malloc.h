//
// Created by rob on 21/12/17.
//

#ifndef REELTM_AGENT_MALLOC_H
#define REELTM_AGENT_MALLOC_H

#include "core_include.h"

namespace reeltm_core {

    class malloc {



        public:

            // constructors
            malloc();
            virtual ~malloc();

            // create a buffer
            void *init(long size);

            // give a couple of to get the data
            char *p_char();

            void *p_mem();

            long *p_long();

            long mem_size();

            void free();

            void append(void *p_data, long data_size);

            long get_hwm();
            void set_hwm(long size);


        private:

            void *p_mem_internal;
            long c_size;
            long internal_c_size;
            long hwm;

        };
};

#endif //REELTM_AGENT_MALLOC_H

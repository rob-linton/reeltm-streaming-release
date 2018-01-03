//
// Created by rob on 21/12/17.
//

#ifndef REELTM_AGENT_SHARED_MEMORY_H
#define REELTM_AGENT_SHARED_MEMORY_H

#include "core_include.h"

namespace reeltm_core {

    class shared_memory {

    public:

        // constructors
        shared_memory();
        virtual ~shared_memory();

        // store the shmem size in the first long
        struct t_shmem_header {
            t_name			shmem_name;
            long			shmem_size;
        };


        // go and attach a shared memory segment to this process
        // if it does not exist then create it
        // if it is already attached then silently exit after setting the pointer to it
        // if the shared memory segment already exists, ignore the size
        int attach_shared_memory(const reeltm_core::t_name shared_memory_name, const long size, const bool ftruncate_size, const bool has_header);

        // attach the shared memory and return a pointer to the start
        // only use this if we know it already exists
        void *attach_shared_memory(const reeltm_core::t_name name, const bool has_header);

        // detach the shared memory
        int detach_shared_memory();

        // destroy the shared memory segment permanently
        int destroy_shared_memory();
        int destroy_shared_memory(void *p_start_shared_memory, long shared_memory_size, reeltm_core::t_name shared_memory_name);

        // clean up shared memory
        // to be used if it is not already mapped
        int cleanup_shared_memory(const reeltm_core::t_name shared_memory_name);

        // msync a shared memory segment
        int sync(bool a_sync);
        int sync(void *p_start_shared_memory, long shared_memory_size, bool a_sync);

        // --- PROPERTIES --- //

        // property to get the shared memory name, ignores any passed in values
        char *get_name();

        // property to get the shared memory start location, ignores any passed in values
        void *get_shmem_start();
        void *get_data_start();
        //void *get_data_start();

        // get the shared memory size
        long get_shmem_size();
        long get_data_size();
        //long get_hidden_size();

        // get the max records
        //long get_max_records();

        // get the record size
        //long get_record_size();

        // this method checks to make sure we have fulfilled all of the requirements prior to
        // executing any methods that require all of the initilisation to be completed
        bool init_ok();

        // does this shmem have a header
        bool c_has_header;

        // extend the shared memory
        //long extend_shared_memory(fd_core::t_name shared_memory_name, long size);

        // round up to the nearest page size
        long round_up_to_page_size(long size);


    private:

        // the shared memory segment start location
        void *cp_start_shared_memory;

        // the name of the shared memory segment
        reeltm_core::t_name	c_shared_memory_name;

        // shared memory size
        long c_shared_memory_size;
        long c_shared_memory_data_size;

        // some interesting private vars for list usage
        //long c_max_records;
        //long c_record_size;
    };

};


#endif //REELTM_AGENT_SHARED_MEMORY_H

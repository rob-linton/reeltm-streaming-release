//
// Created by rob on 21/12/17.
//

#ifndef REELTM_AGENT_STORAGE_H
#define REELTM_AGENT_STORAGE_H

#include "simple_include.h"

namespace reeltm_simple {

    class storage {


    public:

        // header record for storage
        struct t_storage_header {
            //fd_core::shared_memory::t_shmem_header	shmem_header;
            char									pool_name[5];
            reeltm_core::lock::t_mutex					mutex;
            long									size;
            long									high_water_mark_offset;
        };

        // constructors
        storage();
        virtual ~storage();

        // clear the storage pool so we can reuse it
        void clear();

	    // attach the storage pool, if it doesn't exist then create it
        virtual void attach_storage(reeltm_core::t_name shared_memory_name, long size);

        // this attach assumes that we want the shared memory managed externally and that it is already created
        virtual void attach_storage(void *start, long size);

        // this attach assumes that we want the shared memory managed externally and that it is already created
        virtual void create_storage(void *start, long size);

        // detach the shared memory
        virtual void detach_storage();

        // destroy the shared memory segment permanently
        virtual void destroy_storage();

        // allocate a section and return the offset to it
        virtual long get_storage_section(long size);

        // get the used space (minus header)
        virtual long get_used_space();

        // get the space left
        virtual long get_total_space();

        // convert an offset into a pointer
        virtual void *findrec(long offset);

        // cleanup pool
        virtual void cleanup(reeltm_core::t_name shared_memory_name);

        // get the current offset
        long get_current_high_water_mark_offset();

        // get the start of the storage area after the header
        void *get_storage_start();

        // handle to the shared memory object that this class uses
        reeltm_core::shared_memory *co_shmem;

        // start location for the shared memory
        void	*cp_start;

        // pointer to the storage header
        t_storage_header *cp_storage_header;

    private:

        // create a lock helper class
        reeltm_core::lock *co_lock;

        // init ok
        bool init_ok;


    };
};


#endif //REELTM_AGENT_STORAGE_H

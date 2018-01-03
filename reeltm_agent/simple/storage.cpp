//
// Created by rob on 21/12/17.
//

#include "storage.h"

namespace reeltm_simple {

    // ----------------------------------------------------------------------------------------------------
    storage::storage()
    {
        co_lock = NULL;
        co_shmem = NULL;

        co_lock = new reeltm_core::lock();

        init_ok = false;

        // initilise the two objects used
        co_shmem = new reeltm_core::shared_memory();

        //std::cout << "STORAGE" << std::endl;

    };
    // ----------------------------------------------------------------------------------------------------
    storage::~storage()
    {
        delete co_lock;

        if (co_shmem != NULL)
        {
            delete co_shmem;
        }

        //std::cout << "~STORAGE" << std::endl;
    };

    // ----------------------------------------------------------------------------------------------------
    void storage::clear()
    {

        // so we need to initilise the header record
        cp_storage_header = (t_storage_header *)co_shmem->get_data_start();

        // now initilise the mutex
        co_lock->attach(&(cp_storage_header->mutex), true);

        // set the high_water_mark to the end of the header record
        cp_storage_header->high_water_mark_offset = sizeof(t_storage_header);

    }
    // ----------------------------------------------------------------------------------------------------
    void storage::attach_storage(reeltm_core::t_name shared_memory_name, long size)
    {
        int r1;
        //t_storage_header *p_storage_header;

        // first we attach the shared memory
        r1 = co_shmem->attach_shared_memory(shared_memory_name, size, true, true);

        // check for errors
        if (r1 == FD_CORE_SHMEM_EXISTS)
        {

            // set the header
            cp_storage_header = (t_storage_header *)co_shmem->get_data_start();

            // shmem already exists, as it was just opened
            init_ok = true;

        } else if (r1 == 0)
        {
            // then the shmem was created and opened

            // so we need to initilise the header record
            cp_storage_header = (t_storage_header *)co_shmem->get_data_start();

            // now initilise the mutex
            co_lock->attach(&(cp_storage_header->mutex), true);

            // set the high_water_mark to the end of the header record
            cp_storage_header->high_water_mark_offset = sizeof(t_storage_header);

            init_ok = true;

        } else
        {
            reeltm_core::misc::log_error("STORAGE::ATTACH_STORAGE", r1, true);
        };

        // now set the size
        cp_storage_header->size = co_shmem->get_data_size();

        // set the start
        cp_start = co_shmem->get_data_start();
    };
    // ----------------------------------------------------------------------------------------------------	
    void storage::attach_storage(void *start, long size)
    {

        //t_storage_header *p_storage_header;

        // set the storage header
        cp_storage_header = (t_storage_header *)start;

        // now set the size
        cp_storage_header->size = size;

        // now set the class start
        cp_start = start;

        init_ok = true;

    };
    // ----------------------------------------------------------------------------------------------------	
    void storage::create_storage(void *start, long size)
    {

        //t_storage_header *p_storage_header;

        // set the storage header
        cp_storage_header = (t_storage_header *)start;

        // now set the size
        cp_storage_header->size = size;

        // now set the class start
        cp_start = start;

        // now initilise the mutex
        co_lock->attach(&(cp_storage_header->mutex), true);

        // set the high_water_mark to the end of the header record
        cp_storage_header->high_water_mark_offset = sizeof(t_storage_header);

        //set the name
        strcpy(cp_storage_header->pool_name, "POOL");

        init_ok = true;

    };
    // ----------------------------------------------------------------------------------------------------	

    void storage::detach_storage()
    {
        int r1 = 0;

        if (!init_ok) return;

        if (co_shmem != NULL)
        {
            // detach it
            r1 = co_shmem->detach_shared_memory();
        }

        // check for errors
        if (r1 != 0)
            reeltm_core::misc::log_error("STORAGE::DETACH_STORAGE", r1, true);

    };
    // ----------------------------------------------------------------------------------------------------			
    void storage::destroy_storage()
    {
        int r1 = 0;

        if (!init_ok)
            reeltm_core::misc::log_error("STORAGE::DESTROY_STORAGE", FD_SIMPLE_STORAGE_NOT_INITILISED, true);


        if (co_shmem != NULL)
        {
            // destroy it
            r1 = co_shmem->destroy_shared_memory();
        }

        // check for errors
        if (r1 != 0)
            reeltm_core::misc::log_error("STORAGE::DESTROY_STORAGE", r1, true);

    };
    // ----------------------------------------------------------------------------------------------------
    // cleanup pool
    void storage::cleanup(reeltm_core::t_name shared_memory_name)
    {
        if (co_shmem != NULL)
        {
            co_shmem->cleanup_shared_memory(shared_memory_name);
        };
    };
    // ----------------------------------------------------------------------------------------------------
    long storage::get_storage_section(long size)
    {
        int r1;
        long current_hwm;

        if (!init_ok)
            reeltm_core::misc::log_error("STORAGE::GET_STORAGE_SECTION", FD_SIMPLE_STORAGE_NOT_INITILISED, true);


        //t_storage_header *p_storage_header;

        // so we need to initilise the header record
        //p_storage_header = (t_storage_header *)co_shmem->get_start();

        // attach the lock object helper
        co_lock->attach(&(cp_storage_header->mutex), false);

        // now we lock it
        r1 = co_lock->setlock(true);
        if (r1 != 0)
            reeltm_core::misc::log_error("STORAGE::GET_STORAGE_SECTION", FD_SIMPLE_UNABLE_TO_LOCK_STORAGE, true);


        // now find out the current high water mark
        current_hwm = cp_storage_header->high_water_mark_offset;

        // check to see if we have enough memory available
        if (current_hwm + size > cp_storage_header->size)
        {
            // unlock it
            co_lock->unlock();

            // throw an error
            reeltm_core::misc::log_error("STORAGE::GET_STORAGE_SECTION", FD_SIMPLE_UNABLE_TO_ALLOCATE_STORAGE_PIECE, true);
        };

        // update it to the new value
        cp_storage_header->high_water_mark_offset = cp_storage_header->high_water_mark_offset + size;

        // now unlock it
        co_lock->unlock();

        // return the offset to the allocated piece
        return current_hwm;
    };
    // ----------------------------------------------------------------------------------------------------			
    long storage::get_current_high_water_mark_offset()
    {
        //t_storage_header *p_storage_header;

        if  (!init_ok)
            reeltm_core::misc::log_error("STORAGE::GET_CURRENT_HIGH_WATER_MARK_OFFSET", FD_SIMPLE_STORAGE_NOT_INITILISED, true);

        // so we need to initilise the header record
        //p_storage_header = (t_storage_header *)co_shmem->get_start();

        // now return it
        return cp_storage_header->high_water_mark_offset;
    };
    // ----------------------------------------------------------------------------------------------------
    long storage::get_used_space()
    {
        //t_storage_header *p_storage_header;

        if  (!init_ok)
            reeltm_core::misc::log_error("STORAGE::GET_USED_SPACE", FD_SIMPLE_STORAGE_NOT_INITILISED, true);


        // so we need to initilise the header record
        //p_storage_header = (t_storage_header *)co_shmem->get_start();

        // now return it
        return cp_storage_header->high_water_mark_offset - sizeof(t_storage_header);

    };
    // ----------------------------------------------------------------------------------------------------
    long storage::get_total_space()
    {
        //t_storage_header *p_storage_header;

        if  (!init_ok)
            reeltm_core::misc::log_error("STORAGE::GET_TOTAL_SPACE", FD_SIMPLE_STORAGE_NOT_INITILISED, true);


        // so we need to initilise the header record
        //cp_storage_header = (t_storage_header *)co_shmem->get_start();

        // now return it
        return cp_storage_header->size - sizeof(t_storage_header);
    };
    // ----------------------------------------------------------------------------------------------------
    void *storage::findrec(long offset)
    {
        void *p_start;

        // get the start address
        p_start = cp_start;

        // add on the offset and return it
        return (char *) p_start + offset;

    };
    // ----------------------------------------------------------------------------------------------------	
    void *storage::get_storage_start()
    {
        void *p_start;

        // get the start address
        p_start = cp_start;

        // add on the offset and return it
        return (char *) p_start + sizeof(t_storage_header);
    };
};
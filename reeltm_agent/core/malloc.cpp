//
// Created by rob on 21/12/17.
//

#include "malloc.h"


namespace reeltm_core {

    // ----------------------------------------------------------------------------------------------------
    // constructors
    malloc::malloc()
    {
        p_mem_internal = NULL;
        c_size = 0;
        internal_c_size = 0;
        hwm = 0;
    };
    // ----------------------------------------------------------------------------------------------------
    void *malloc::init(long size)
    {

        // check if we havn't already used this malloc object
        if (p_mem_internal != NULL)
        {
            //std::cout << "#init:Freed : " << p_mem_internal << "\n";

            // we have used it before, so free the memory
            std::free(p_mem_internal);
        }

        // if it is 0 then set the pointer to NULL and exit
        if (size == 0)
        {
            p_mem_internal = NULL;
            internal_c_size = 0;

        }
        else
        {
            internal_c_size = size + 1;

            // allocate the memory
            p_mem_internal = std::malloc(internal_c_size);

            //std::cout << "#init:Alloc : " << p_mem_internal << "\n";

            // now zero it out
            memset(p_mem_internal, 0, internal_c_size);
        }

        // store the size
        c_size = size;

        hwm = size;

        // now return the pointer
        return p_mem_internal;
    }
    // ----------------------------------------------------------------------------------------------------
    void malloc::append(void *p_data, long data_size)
    {
        void *p_new_data;
        long new_size;
        void *new_p_data_start;

        // get the new size
        new_size = c_size + data_size;

        internal_c_size = new_size + 1;

        // allocate the memory
        p_new_data = std::malloc(internal_c_size);

        if (c_size != 0)
        {
            // now copy the old data in
            memcpy(p_new_data, p_mem_internal, c_size);
        }

        // now get the start of the new data
        new_p_data_start = (char *)p_new_data + c_size;

        // now zero out the new data
        memset(new_p_data_start, 0, data_size + 1);

        // now add the new data
        memcpy(new_p_data_start, p_data, data_size);

        // now delete the old malloc
        std::free(p_mem_internal);

        // now set it to the new one
        p_mem_internal = p_new_data;

        // and set the new size
        c_size = new_size;

        // set the hwm
        hwm = new_size;

    };
    // ----------------------------------------------------------------------------------------------------
    malloc::~malloc()
    {
        // check if we havn't already used this malloc object
        if (p_mem_internal != NULL)
        {
            //std::cout << "#~malloc:Freed : " << p_mem_internal << "\n";

            // we have used it before, so free the memory
            std::free(p_mem_internal);
        }

        p_mem_internal = NULL;
        c_size = 0;
        hwm = 0;
    };
    // ----------------------------------------------------------------------------------------------------
    char *malloc::p_char()
    {
        return (char *) p_mem_internal;
    }
    // ----------------------------------------------------------------------------------------------------
    long *malloc::p_long()
    {
        return (long *) p_mem_internal;
    }

    // ----------------------------------------------------------------------------------------------------
    void *malloc::p_mem()
    {
        return p_mem_internal;
    }
    // ----------------------------------------------------------------------------------------------------
    long malloc::mem_size()
    {
        return c_size;
    }
    // ----------------------------------------------------------------------------------------------------
    void malloc::free()
    {

        //std::cout << "#free:Freed : " << p_mem_internal << "\n";

        // check if we havn't already used this malloc object
        if (p_mem_internal != NULL)
        {
            // we have used it before, so free the memory
            std::free(p_mem_internal);
        }

        p_mem_internal = NULL;
        c_size = 0;
        hwm = 0;
    }
    // ----------------------------------------------------------------------------------------------------
    long malloc::get_hwm()
    {
        return hwm;
    }
    // ----------------------------------------------------------------------------------------------------
    void malloc::set_hwm(long size)
    {
        hwm = size;
    }
    // ----------------------------------------------------------------------------------------------------

}
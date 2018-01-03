//
// Created by rob on 21/12/17.
//

#include "shared_memory.h"

namespace reeltm_core {

	// ----------------------------------------------------------------------------------------------------
	shared_memory::shared_memory()
	{

	};
	// ----------------------------------------------------------------------------------------------------
	shared_memory::~shared_memory()
	{
		// clean up
		detach_shared_memory();
	};
    // ------------------------------------------------------------------------------------------------------	
    int shared_memory::attach_shared_memory(const reeltm_core::t_name shared_memory_name, const long size, const bool ftruncate_size, const bool has_header)
    {
        int shmem_map_mode;
        int shmem_map_flags;
        int shmem_fd;
        int shmem_open_flags;
        int shmem_open_permissions;
        bool shmem_exists = false;
        int returnval;
        t_shmem_header *p_shmem_header;
        struct stat buf;
        int return_val = 0;

        // set the properties
        strcpy(c_shared_memory_name, shared_memory_name);
        c_shared_memory_data_size = size;
        c_has_header = has_header;
        shmem_exists = false;

	    // call unmap first in case we map twice in the same object
	    detach_shared_memory();

        if ( has_header )
        {
            c_shared_memory_size = size + sizeof(t_shmem_header);
        } else
        {
            c_shared_memory_size = size;
        }


        // set these to the default values
        //c_max_records = 1;
        //c_record_size = size;

        // set the permissions on the object to allow everyone access (*** May need to nail this down in future ***)
        shmem_open_permissions = S_IRWXO|S_IRWXG|S_IRWXU;

        // set the open mode to fail if it already exists
        shmem_open_flags = O_CREAT|O_RDWR|O_EXCL;

        // if the name starts with a / then we assume we want a disk file rather than a shared memory segment
        if (strncmp(shared_memory_name, "/", 1) == 0)
        {
            // we want a disk file
            shmem_fd = open(shared_memory_name, shmem_open_flags, shmem_open_permissions);
            //std::cout << "OPEN:" << shmem_fd << std::endl;
        }
        else
        {
            // we want a shared memory segment
            shmem_fd = shm_open(shared_memory_name, shmem_open_flags, shmem_open_permissions);
            //std::cout << "OPEN:" << shmem_fd << std::endl;
        }

        // if the shared memory segment already exists then try again without the create flag
        if (shmem_fd < 0 and errno == EEXIST)
        {

            // the memory already exists, so change the flags
            shmem_open_flags = O_RDWR;

            // if the name starts with a / then we assume we want a disk file rather than a shared memory segment
            if (strncmp(shared_memory_name, "/", 1) == 0)
            {
                // we want a disk file
                shmem_fd = open(shared_memory_name, shmem_open_flags, shmem_open_permissions);
                //std::cout << "OPEN:" << shmem_fd << std::endl;
            }
            else
            {
                // we want a shared memory segment
                shmem_fd = shm_open(shared_memory_name, shmem_open_flags, shmem_open_permissions);
                //std::cout << "OPEN:" << shmem_fd << std::endl;
            }

            // and set the exists flag to true
            shmem_exists = true;
        }
        else if (shmem_fd < 0)
        {
            return FD_CORE_SHMEM_OPEN_ERROR;
        };

        // now make sure we opened it ok
        if (shmem_fd < 0)
        {
            // return the error opening the file
            return FD_CORE_SHMEM_OPEN_ERROR;
        };

        // if this was created then adjust its size
        if (! shmem_exists && ftruncate_size) {

            // first we check if we passed in 0
            if (size == 0) throw FD_CORE_SHMEM_CREATE_WITH_0_SIZE;

            returnval = ftruncate(shmem_fd, c_shared_memory_size);

            // check if we got the memory we wanted
            if  (returnval != 0)
            {
                return FD_CORE_UNABLE_TO_FTRUNCATE_MEM;
            }
        };


        // set up the permissions
        shmem_map_mode = PROT_READ|PROT_WRITE;



        // here we need to check for raw devices, we do this by looking at the file name and
        // if it starts with a /dev then we assume it is a raw device
        if (strncmp(shared_memory_name, FD_CORE_RAW, FD_CORE_RAW_SUBSTRING) == 0 || strncmp(shared_memory_name, FD_CORE_TMP_RAW, FD_CORE_TMP_RAW_SUBSTRING) == 0)
        {

            // set up the flags
            shmem_map_flags = MAP_SHARED|MAP_FILE;
            //shmem_map_flags = MAP_SHARED;

            cp_start_shared_memory = mmap(0, c_shared_memory_size, shmem_map_mode, shmem_map_flags, shmem_fd, 0);
	        //std::cout << "mmap:3 " << cp_start_shared_memory << std::endl;
            //std::cout << "SHARED MEMORY REQUESTED:" << c_shared_memory_size << "\n";

        } else
        {

            // set up the flags
            shmem_map_flags = MAP_SHARED;

            // get info on the file
            // we can do this as fstat will work for all files and devices except raw devices
            returnval =  fstat(shmem_fd, &buf);

            // set the shared memeory total size
            c_shared_memory_size = buf.st_size;

            // now map the shared memory into my process space
            //cp_start_shared_memory = mmap(0, size, shmem_map_mode, shmem_map_flags, shmem_fd, 0);
            cp_start_shared_memory = mmap(0, c_shared_memory_size, shmem_map_mode, shmem_map_flags, shmem_fd, 0);
	        //std::cout << "mmap:4 " << cp_start_shared_memory << std::endl;
            //std::cout << "SHARED MEMORY REQUESTED:" << c_shared_memory_size << "\n";
        };

        return_val = errno;

        if (cp_start_shared_memory < 0) {

            return FD_CORE_SHMEM_MAP_ERROR;
        };

        // now delete the file handle as we no longer need it
        close(shmem_fd);
        //std::cout << "CLOSE" << shmem_fd << std::endl;

        // now lock it into memory
        //returnval = mlock(cp_start_shared_memory, buf.st_size);

        //if (returnval < 0) {
        //	return errno;
        //};

        if (!shmem_exists && has_header)
        {
            // now set the shmem size in the header
            p_shmem_header = (t_shmem_header *)cp_start_shared_memory;
            p_shmem_header->shmem_size = c_shared_memory_size;
            strncpy(p_shmem_header->shmem_name, shared_memory_name, sizeof(t_name));
        }
        else if ( strncmp(shared_memory_name, FD_CORE_RAW, FD_CORE_RAW_SUBSTRING) == 0 || strncmp(shared_memory_name, FD_CORE_TMP_RAW, FD_CORE_TMP_RAW_SUBSTRING) == 0)
        {
            // now set the shmem size in the header
            p_shmem_header = (t_shmem_header *)cp_start_shared_memory;
            p_shmem_header->shmem_size = c_shared_memory_size;
            strncpy(p_shmem_header->shmem_name, shared_memory_name, sizeof(t_name));
        };

        if (shmem_exists) {
            return FD_CORE_SHMEM_EXISTS;
        };

        return 0;
    };
/*
	// ------------------------------------------------------------------------------------------------------
	long shared_memory::extend_shared_memory(reeltm_core::t_name shared_memory_name, long extend_size)
	{

		int shmem_fd;
		int shmem_open_flags;
		int shmem_open_permissions;
		int returnval; 		
		long new_size;
		struct stat buf;
		int error;
				
		// set the permissions on the object to allow everyone access (*** May need to nail this down in future ***)
		shmem_open_permissions = S_IRWXO|S_IRWXG|S_IRWXU;
		
		// set the open flags
		shmem_open_flags = O_RDWR;
		
		// now open it
		shmem_fd = shm_open(shared_memory_name, shmem_open_flags, shmem_open_permissions);
		
		// now make sure we opened it ok
		if (shmem_fd < 0)
		{
			// return the error opening the file
			return FD_CORE_SHMEM_OPEN_ERROR;
		};
		
		// get info on the file
		returnval =  fstat(shmem_fd, &buf);
		
		// get the new size
		new_size = buf.st_size + extend_size;

		// now resize it
		returnval = ftruncate(shmem_fd, new_size);
		error = errno;
		
		// now delete the file handle as we no longer need it
		close(shmem_fd);
		
		// now detach it
		detach_shared_memory();
		
		// now reattach it
		attach_shared_memory(c_shared_memory_name);
		
		// return 0;
		return 0;
	};
*/
/*
	// ------------------------------------------------------------------------------------------------------
	int shared_memory::attach_shared_memory(reeltm_core::t_name shared_memory_name, long record_size, long max_records)
	{
		long size;
		int returnval;
		
		size = record_size * max_records;
		
		returnval =  attach_shared_memory(shared_memory_name, size);
		
		// now set the values in the class
		c_max_records = max_records;
		c_record_size = record_size;
		
		return returnval;
	};
*/
    // ------------------------------------------------------------------------------------------------------
    int shared_memory::sync(void *p_start_shared_memory, long shared_memory_size, bool a_sync)
    {
        int returnval = 0;
        long new_size;

        // make sure we have a multiple of the page size
        new_size = round_up_to_page_size(shared_memory_size);

        if (a_sync)
        {
            returnval = msync(p_start_shared_memory, new_size, MS_ASYNC);
        }
        else
        {
            returnval = msync(p_start_shared_memory, new_size, MS_SYNC);
        }

        return returnval;

    };
    // ------------------------------------------------------------------------------------------------------
    int shared_memory::sync(bool a_sync)
    {
        int returnval = 0;
        long new_size;

        // make sure we have a multiple of the page size
        new_size = round_up_to_page_size(c_shared_memory_size);

        if (a_sync)
        {
            returnval = msync(cp_start_shared_memory, new_size, MS_ASYNC);
        }
        else
        {
            returnval = msync(cp_start_shared_memory, new_size, MS_SYNC);
        }

        return returnval;
    };
    // ------------------------------------------------------------------------------------------------------

    int shared_memory::detach_shared_memory()
    {
        int returnval = 0;

        if (! init_ok()) return FD_CORE_INIT_FAIL;

        returnval = munmap(cp_start_shared_memory, c_shared_memory_size);
	    //std::cout << "munmap:" << cp_start_shared_memory << std::endl;

        if (returnval < 0) {

            return FD_CORE_UNABLE_TO_DETACH_SHMEM;
        };

        // now set the start to NULL
        cp_start_shared_memory = NULL;

        return 0;

    };
    // ------------------------------------------------------------------------------------------------------
    int shared_memory::destroy_shared_memory()
    {
        int retval = 0;

        if (! init_ok()) return 0;

        retval = destroy_shared_memory(cp_start_shared_memory, c_shared_memory_size, c_shared_memory_name);

        if (retval == 0)
        {
            // reset the object
            strcpy(c_shared_memory_name, "");
            c_shared_memory_size = 0;
            cp_start_shared_memory = NULL;
        };

        return retval;
    };
    // ------------------------------------------------------------------------------------------------------
    int shared_memory::destroy_shared_memory(void *p_start_shared_memory, long shared_memory_size, reeltm_core::t_name shared_memory_name)
    {
        int returnval = 0;

        // unlink it first
        returnval = munmap(p_start_shared_memory, shared_memory_size);


        if (returnval < 0) {

            return FD_CORE_UNABLE_TO_UNMAP_SHMEM;
        };


        // delete the shared memory object
        returnval = cleanup_shared_memory(shared_memory_name);

        if (returnval < 0) {

            return FD_CORE_UNABLE_TO_UNLINK_SHMEM;
        };

        return 0;
    };

    // ------------------------------------------------------------------------------------------------------
    int shared_memory::cleanup_shared_memory(const reeltm_core::t_name shared_memory_name)
    {

        int returnval = 0;

        // if it starts with a /dev then we assume it is a device
        if (strncmp(shared_memory_name, FD_CORE_RAW, 4) == 0)
        {
            // do nothing as it is a device
        }
            // if it starts with a / then we assume it is a file
        else if (strncmp(shared_memory_name, "/", 1) == 0)
        {
            // its a file
            unlink(shared_memory_name);
        }
        else
        {
            // delete the shared memory object
            returnval = shm_unlink(shared_memory_name);
        }
        if (returnval < 0) {

            return FD_CORE_UNABLE_TO_UNLINK_SHMEM;
        };

        return returnval;
    };
    // ------------------------------------------------------------------------------------------------------	
    char *shared_memory::get_name()
    {
        if (! init_ok()) return NULL;

        return c_shared_memory_name;
    };

    // ------------------------------------------------------------------------------------------------------	
    void *shared_memory::get_shmem_start()
    {
        if (! init_ok()) return NULL;
        return (char *)cp_start_shared_memory;
    };
    // ------------------------------------------------------------------------------------------------------	
    void *shared_memory::get_data_start()
    {
        if (! init_ok()) return NULL;

        if (c_has_header)
        {
            return (char *)cp_start_shared_memory + sizeof(t_shmem_header);
        } else
        {
            return (char *)cp_start_shared_memory;
        };
    };
    // ------------------------------------------------------------------------------------------------------	
    long shared_memory::get_shmem_size()
    {
        if (! init_ok()) return FD_CORE_INIT_FAIL;
        return c_shared_memory_size;
    };
    // ------------------------------------------------------------------------------------------------------	
    long shared_memory::get_data_size()
    {
        if (! init_ok()) return FD_CORE_INIT_FAIL;
        return c_shared_memory_data_size;
    };
/*
	// ------------------------------------------------------------------------------------------------------	
	long shared_memory::get_max_records()
	{
		if (! init_ok()) {return NULL;};
		return c_max_records;
	};
	// ------------------------------------------------------------------------------------------------------		
	long shared_memory::get_record_size()
	{
		if (! init_ok()) {return NULL;};
		return c_record_size;
	};
*/
    // ------------------------------------------------------------------------------------------------------		
    bool shared_memory::init_ok()
    {
        if (strcmp(c_shared_memory_name, "") == 0
            or c_shared_memory_size == 0
            or cp_start_shared_memory == NULL) {

            return false;
        } else
        {
            return true;
        }
    };
    // ------------------------------------------------------------------------------------------------------
    // attach the shmem if we know it already exists and return a pointer to the start
    void *shared_memory::attach_shared_memory(const reeltm_core::t_name name, const bool has_header)
    {
        int shmem_map_mode;
        int shmem_map_flags;
        int shmem_fd;
        int shmem_open_flags;
        int shmem_open_permissions;
        int returnval;
        struct stat buf;
        long shared_memory_size = 0;

	    // call unmap first in case we map twice in the same object
	    detach_shared_memory();

        // set the name
        strncpy(c_shared_memory_name, name, sizeof(c_shared_memory_name));
        c_has_header = has_header;

        // set the permissions on the object to allow everyone access (*** May need to nail this down in future ***)
        shmem_open_permissions = S_IRWXO|S_IRWXG|S_IRWXU;

        // set the open flags
        shmem_open_flags = O_RDWR;

        // if the name starts with a / then we assume we want a disk file rather than a shared memory segment
        if (strncmp(c_shared_memory_name, "/", 1) == 0 || strncmp(c_shared_memory_name, "./", 2) == 0)
        {
            // we want a disk file
            shmem_fd = open(c_shared_memory_name, shmem_open_flags, shmem_open_permissions);
            //std::cout << "OPEN:" << shmem_fd << std::endl;
        }
        else
        {
            // we want a shared memory segment
            shmem_fd = shm_open(c_shared_memory_name, shmem_open_flags, shmem_open_permissions);
            //std::cout << "OPEN:" << shmem_fd << std::endl;
        }

        //std::cout << "shmem_fd:" << shmem_fd << std::endl;

        // now make sure we opened it ok
        if (shmem_fd < 0)
        {
            // return the error opening the file
            //std::cout << "*** error opening shared memory FD_CORE_SHMEM_OPEN_ERROR, errno was " << errno << ":" << ENOENT << " ***\n";

            return NULL;
        };

        // now when we check the size make sure
        // it isn't a raw file by looking for the /dev
        if (strncmp(name, FD_CORE_RAW, 4) == 0)
        {
            if ( has_header )
            {
                // set up the permissions
                shmem_map_mode = PROT_READ|PROT_WRITE;

                // set up the flags
                shmem_map_flags = MAP_SHARED;

                // temporarily attach the memory
                cp_start_shared_memory = mmap(0, sizeof(t_shmem_header), shmem_map_mode, shmem_map_flags, shmem_fd, 0);
	            //std::cout << "mmap:1 " << cp_start_shared_memory << std::endl;

                // it is a raw file so get the size from the header
                shared_memory_size=((t_shmem_header *)cp_start_shared_memory)->shmem_size;

                // now unmap the temp memory
                returnval = munmap(cp_start_shared_memory, sizeof(t_shmem_header));

            }
            else
            {
                return (void *)FD_CORE_SHMEM_NO_HEADER;
            };
        }
        else
        {
            // get info on the file
            returnval =  fstat(shmem_fd, &buf);

            shared_memory_size = buf.st_size;
        };


        // now check its size if it is 0 then it didn't previously exist
        if (shared_memory_size == 0)
        {
            // destroy it
            returnval = shm_unlink(name);

            std::cout << "*** FD_CORE_SHMEM_DOES_NOT_EXIST ***\n";
            return NULL;
        }

        // set up the permissions
        shmem_map_mode = PROT_READ|PROT_WRITE;

        // set up the flags
        shmem_map_flags = MAP_SHARED;


        // now map the shared memory into my process space
        //cp_start_shared_memory = mmap(0, size, shmem_map_mode, shmem_map_flags, shmem_fd, 0);
        cp_start_shared_memory = mmap(0, shared_memory_size, shmem_map_mode, shmem_map_flags, shmem_fd, 0);
	    //std::cout << "mmap:2 " << cp_start_shared_memory << std::endl;

        //std::cout << "SHARED MEMORY REQUESTED:" << shared_memory_size << "\n";

        if (cp_start_shared_memory < 0) {

            std::cout << "*** FD_CORE_SHMEM_MAP_ERROR ***\n";
            return NULL;
        };


        // now delete the file handle as we no longer need it
        close(shmem_fd);
        //std::cout << "CLOSE:" << shmem_fd << std::endl;

        // now lock it into memory
        //returnval = mlock(cp_start_shared_memory, buf.st_size);

        //if (returnval < 0) {
        //	//return errno;
        //	return NULL;
        //};

        if ( has_header )
        {
            // add the size of the long to the shmem area
            c_shared_memory_size = shared_memory_size;
            c_shared_memory_data_size = shared_memory_size - sizeof(t_shmem_header);

            // now return the start of the data, not the start of the shmem segment
            return (char *)cp_start_shared_memory + sizeof(t_shmem_header);

        }
        else
        {
            // add the size of the long to the shmem area
            c_shared_memory_size = shared_memory_size;
            c_shared_memory_data_size = shared_memory_size;

            return (char *)cp_start_shared_memory;
        }


/*		
		
		long shmem_size;
		t_shmem_header *p_shmem_header;
		int r1;
		
		// first attach the shmem object the same size as the t_shmem_header
		r1 = attach_shared_memory(name, sizeof(t_shmem_header), false);
		
		// did we attach it for the first time
		if (r1 != FD_CORE_SHMEM_EXISTS) 
		{
			// destroy it, because it would have attached it
			destroy_shared_memory();
			//detach_shared_memory();
			
			// it does not exist so raise an error and exit
			return NULL;
		};
		
		// now get the start
		p_shmem_header = (t_shmem_header *) get_start();
		
		// get the shmem information
		shmem_size = p_shmem_header->shmem_size;
		
		// now detach it
		detach_shared_memory();
		
		// add the size of the long to the shmem area
		c_shared_memory_size = shmem_size;
		
		// now re-attach it using the correct size
		attach_shared_memory(name, shmem_size, true);
		
		// now get the start
		p_shmem_header = (t_shmem_header *)get_start();
		
		// now return it
		return p_shmem_header;
*/
    };
    // ------------------------------------------------------------------------------------------------------
    long shared_memory::round_up_to_page_size(long size)
    {
        long page_size;
        long floor_size;
        long new_size;

        page_size = sysconf(_SC_PAGE_SIZE);

        // get the floor of the passed in size / page_size;
        floor_size = floor(size / page_size);

        // now add the page size
        new_size = (floor_size * page_size) + page_size;

        return new_size;

    };
    // ----------------------------------------------------------------------------------------------------
};
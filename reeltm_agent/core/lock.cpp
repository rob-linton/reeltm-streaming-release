//
// Created by rob on 21/12/17.
//

#include "lock.h"


namespace reeltm_core {

    // ----------------------------------------------------------------------------------------------------
    lock::lock()
    {
        // initialise the internal vars to a safe value
        cp_start_mutex = NULL;
    };
    // ----------------------------------------------------------------------------------------------------
    lock::~lock()
    {
        // clean up
    };
    // ----------------------------------------------------------------------------------------------------
    int lock::attach(void *p_start, bool init)
    {
        int returnval = 0;
        pthread_mutexattr_t c_attr;

        // set the start location
        cp_start_mutex = (t_mutex *) p_start;


        // if we wish to set the value of it for the first time then run sem_init
        if (init)
        {


            // now initilise the attribute values
            returnval = pthread_mutexattr_init(&c_attr);
            if (returnval != 0) return returnval;

            // set the type of mutex to be error check
            returnval = pthread_mutexattr_settype(&c_attr, PTHREAD_MUTEX_ERRORCHECK);
            if (returnval != 0) return returnval;

            //-----------------------------------------------------------------------------
            // not supported under OSX
            //-----------------------------------------------------------------------------
            returnval = pthread_mutexattr_setpshared(&c_attr, PTHREAD_PROCESS_SHARED);
			if (returnval != 0) return returnval;
            //-----------------------------------------------------------------------------

            // now initilise the attribute values
            returnval = pthread_mutex_init(cp_start_mutex, &c_attr);
            if (returnval != 0) return returnval;

            // now destroy the mutex attr
            returnval = pthread_mutexattr_destroy(&c_attr);
            if (returnval != 0) return returnval;

        };

        return returnval;

    };
    // ----------------------------------------------------------------------------------------------------
    int lock::setlock(void *p_start)
    {
        int returnval = 0;

        // attach the lock
        returnval = attach(p_start, true);

        if (returnval != 0) return returnval;

        // now lock it
        returnval = setlock(true);

        return returnval;

    };
    // ----------------------------------------------------------------------------------------------------
/*
	int lock::setlock(bool wait)
	{
		int returnval;

		// attempt to lock the resource
		returnval = pthread_mutex_lock(cp_start_mutex);

std::cout << getpid() << ":" << "successful LOCK" << ":" << returnval << "\n";

		return returnval;

	}
*/

    // ----------------------------------------------------------------------------------------------------
    int lock::setlock(bool wait)
    {
        int returnval = 0;
        int loop_long;
        int loop_short;

        // return a -1 if the pointer has not been set yet
        if (! init_ok()) {return FD_CORE_INIT_FAIL;};

        // check whether we wait
        if (wait)
        {
            // we have decided to wait so we enter the long loop
            for (loop_long = 0; loop_long < LOOP_LONG_COUNT; loop_long++)
            {

                // attempt to lock the resource
                returnval = pthread_mutex_trylock(cp_start_mutex);

                if (returnval == 0)
                {
                    // if we got the lock then exit

                    return 0;

                } else
                {
                    // now we enter out tight loop to hopefully get the lock in the first spin
                    for (loop_short = 0; loop_short < LOOP_SHORT_COUNT; loop_short++)
                    {
                        // try again
                        returnval = pthread_mutex_trylock(cp_start_mutex);

                        if (returnval == 0)
                        {

                            // if we got the lock in the tight loop so exit

                            return 0;
                        } else
                        {
                            // wait a bit and then try again
                            usleep(LOOP_SHORT_TIME);
                        };
                    };

                };

                // now wait for 1 second
                usleep(LOOP_LONG_TIME);

            };

            // if it fell out of the loop then return an error
            return FD_CORE_ERROR_LOCK_TIMEOUT;

        } else {

            // do not wait
            returnval = pthread_mutex_trylock(cp_start_mutex);

        };

        // return the result of the lock process
        return returnval;

    };

    // ----------------------------------------------------------------------------------------------------
    int lock::unlock(void *p_start) {

        int returnval = 0;

        // attach the lock
        returnval = attach(p_start, true);

        if (returnval != 0) return returnval;

        // now unlock it
        returnval = unlock();

        return returnval;

    };
    // ----------------------------------------------------------------------------------------------------
    int lock::unlock()
    {
        int returnval = 0;

        // make sure we have a valid pointer
        if (! init_ok()) {return FD_CORE_INIT_FAIL;};

        // return the error directly
        returnval =  pthread_mutex_unlock(cp_start_mutex);

        return returnval;
    };

    // ----------------------------------------------------------------------------------------------------
    int lock::is_locked()
    {
        int returnval = 0;

        // make sure we have a valid pointer
        if (! init_ok()) {return FD_CORE_INIT_FAIL;};

        // try to lock it
        returnval = pthread_mutex_trylock(cp_start_mutex);

        if (returnval == 0)
        {
            // we locked it ok so unlock it
            returnval = pthread_mutex_unlock(cp_start_mutex);
        };

        // now return the value
        return returnval;
    };
    // ----------------------------------------------------------------------------------------------------
    bool lock::init_ok()
    {
        // is the pointer still NULL
        if (cp_start_mutex != NULL)
            return true;
        else
            return false;
    };
}
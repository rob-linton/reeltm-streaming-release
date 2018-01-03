//
// Created by rob on 21/12/17.
//

#ifndef REELTM_AGENT_CORE_LOCK_H
#define REELTM_AGENT_CORE_LOCK_H

#include "core_include.h"

namespace reeltm_core {

    class lock
    {

    public:

        //typedef sem_t t_sem_t;		// defines a sem_t as being the same as the one in the library
        typedef pthread_mutex_t t_mutex; // defines a mutex variable
        typedef pthread_mutex_t *t_p_mutex;
        //typedef pthread_mutexattr_t	t_attr; //define an attr type

        // class constructor
        lock();
        ~lock();


        // set the location of the lock, if init is true then init it
        // all this does is set the start location of the sem_t structure
        int attach(void *p_start, bool init);

        // lock the lock, if wait is true then block until a lock is held, else return immediately
        // returns 0 if a lock is got
        // will silently return if it is already locked by this process
        // if it is locked by another process and is not asked to wait, then return the PID of the blocking process
        int setlock(bool wait);

        // here is a shortcut to the most often used call
        // set the lock location and also lock wait it
        int setlock(void *p_start);

        // unlock the lock
        // throws an exception if the unlock fails
        // will silently return if it is already unlocked
        // if it unable to unlock it then return the pid of the locking process
        int unlock();

        // thid one sets the start and unlocks it all in one hit
        int unlock(void *p_start);

        // is the shared memory locked by me or someone else
        // returns 0 if not locked or the PID of the locking process if it is locked
        int is_locked();

    private:

        //t_sem_t	*cp_start_sem_t;		// pointer of type sem_t
        t_mutex *cp_start_mutex;  //pointer of type pthread_mutex_t



        // is it ok
        bool init_ok();

    };
};

#endif //REELTM_AGENT_CORE_LOCK_H

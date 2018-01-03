//
// Created by rob on 19/12/17.
//

#ifndef REELTM_AGENT_UDPTHREAD_H
#define REELTM_AGENT_UDPTHREAD_H

#include "server_include.h"

#define UDP_FILE_LOG_FLAG 1

namespace reeltm_core {



    class UDP_Thread {

    private:

        FILE *ofp;				                // File log
        pthread_t _thread;		                // thread
        int sockfd,n;			                // UDP
        struct sockaddr_in servaddr,cliaddr; 	// UDP
        socklen_t len;			                // UDP
        char mesg[2000];		                // UDP

        struct timeval tvalNow, tvalInit;	    // for time stamp

        double getTimeElapsed(struct timeval end, struct timeval start); // For time stamp


    protected:
        void InternalThreadEntry();


    public:
//        double sensor_data[4];
        bool StartInternalThread();
        void WaitForInternalThreadToExit();
        static void * InternalThreadEntryFunc(void * This);
        UDP_Thread(int port);
        ~UDP_Thread();

    };
};

#endif //REELTM_AGENT_UDPTHREAD_H

//
// Created by rob on 19/12/17.
//



#include "UDP_Thread.h"

namespace reeltm_core {

    UDP_Thread::UDP_Thread (int port) {

        // variable initialization
//        for(int i=0;i<5;i++) sensor_data[i] = 0.0;

        // pthread initialization
        _thread = pthread_self(); // get pthread ID
        pthread_setschedprio(_thread, SCHED_FIFO); // setting priority

        // log file initialization
        //if ( UDP_FILE_LOG_FLAG == 1)	ofp = fopen("sensordata.txt", "w");

        // udp initialization
        sockfd=socket(AF_INET,SOCK_DGRAM,0);
        bzero(&servaddr,sizeof(servaddr));
        servaddr.sin_family = AF_INET;
        servaddr.sin_addr.s_addr=htonl(INADDR_ANY);
        //servaddr.sin_port=htons(14654);
        servaddr.sin_port=htons(port);
        bind(sockfd,(struct sockaddr *)&servaddr,sizeof(servaddr));

    }
    UDP_Thread::~UDP_Thread() {

        pthread_join(_thread, NULL); 	// close the thread
        close(sockfd); 					// close UDP socket
        fclose(ofp);					// close log file
    }

    double UDP_Thread::getTimeElapsed(struct timeval end, struct timeval start)
    {
        return (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.00;
    }

/** Returns true if the thread was successfully started, false if there was an error starting the thread */
    bool UDP_Thread::StartInternalThread()
    {
        return (pthread_create(&_thread, NULL, InternalThreadEntryFunc, this) == 0);
    }

/** Will not return until the internal thread has exited. */
    void UDP_Thread::WaitForInternalThreadToExit()
    {
        (void) pthread_join(_thread, NULL);
    }

    void UDP_Thread::InternalThreadEntry(){



        for (;;)
        {

            len = sizeof(cliaddr);
            n = recvfrom(sockfd,mesg,2000,0,(struct sockaddr *)&cliaddr,&len);

            // pts a null terminator on it
            //mesg[n] = 0;

            std::string str_sensor_data(mesg);
            //std::stringstream stream(str_sensor_data);

            // we now have a packet in mesg of size n
            gettimeofday(&tvalNow, NULL);
            double time_elapsed = getTimeElapsed(tvalNow, tvalInit);
            double time_elapsed_ms = time_elapsed * 1000;
            
            //fprintf(ofp, "%lf\t%s\n", time_elapsed,mesg);
    		std::cout << "Recieved a packet of length: " << n << " in " << time_elapsed_ms << "ms" << std::endl;
	        gettimeofday(&tvalInit, NULL);
/*
            for(int i=0;i<5;i++){
                stream >> sensor_data[i];
            }
*/
            /*
            if ( UDP_FILE_LOG_FLAG == 1) {
                gettimeofday(&tvalNow, NULL);
                double time_elapsed = getTimeElapsed(tvalNow, tvalInit);
                fprintf(ofp, "%lf\t%s\n", time_elapsed,mesg);
            }
             */
        }

    };


    void * UDP_Thread::InternalThreadEntryFunc(void * This) {
        ((UDP_Thread *)This)->InternalThreadEntry(); return NULL;
    }
}
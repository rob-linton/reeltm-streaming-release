//
// Created by rob on 18/12/17.
//

#ifndef REELTM_AGENT_COMMS_H
#define REELTM_AGENT_COMMS_H

#include "core_include.h"

namespace reeltm_core {

    class comms {

    private:
        struct hostent *hp;             /* host information */
        struct sockaddr_in servaddr, myaddr;    /* server address */

        int fd; // socket

    public:
        comms(const char *hostname, int port);

        ~comms();

        int send(std::string message);

        int send(void *start, size_t length);
    };
}

#endif //REELTM_AGENT_COMMS_H

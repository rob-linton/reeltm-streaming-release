//
// Created by rob on 18/12/17.
//


#include "comms.h"


namespace reeltm_core {

    // ----------------------------------------------------------------------------------------------------------------
    comms::comms(const char *hostname, int port)  {


        //
        // create the socket
        //

        if ((fd=socket(AF_INET, SOCK_DGRAM, 0))==-1)
            printf("socket created\n");


        //
        // destination address
        //

        // clear the network structure
        memset((char*)&servaddr, 0, sizeof(servaddr));


        servaddr.sin_family = AF_INET;
        servaddr.sin_port = htons(port); /* look up the address of the server given its name */

        // attempt ti use an ip address, if that doesn't work, go for hostname
        if (inet_aton(hostname, &servaddr.sin_addr)==0) {

            hp = gethostbyname(hostname);
            memcpy((void *)&servaddr.sin_addr, hp->h_addr_list[0], hp->h_length);
        }

    };
    // ----------------------------------------------------------------------------------------------------------------
    comms::~comms() {

        close(fd);
    }
    // ----------------------------------------------------------------------------------------------------------------
    int comms::send(std::string message) {

        if (sendto(fd, message.c_str(), strlen(message.c_str()), 0, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0)
        {
            perror("sendto failed");
            return 0;
        }

    }
    // ----------------------------------------------------------------------------------------------------------------
    int comms::send(void *start, size_t length) {


        if (sendto(fd, start, length, 0, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0)
        {
            perror("sendto failed");
            return 0;
        }

    }
    // ----------------------------------------------------------------------------------------------------------------
}
#include "server/server.h"

// ---------------------------------------------------------------------------------------------------------------------
// mainline
// ---------------------------------------------------------------------------------------------------------------------
int main(int argc, char** argv)
{
    if ( argc <= 1 ) {
        std::cout << "\n";
        std::cout << "reeltm server v1.0\n";
        std::cout << "recieves data from a reeltm agent\n";
        std::cout << "Usage:\n";
        std::cout << "  reeltm_server port\n";
        std::cout << "\n";
        std::cout << "  where:\n";
        std::cout << "         port     = the port to bind to\n";

        std::cout << "\n";
        std::cout << "  example:\n";
        std::cout << "         reeltm_server 20000\n\n";


        return 1;
    }

    // get the port
    std::string s_port = argv[1];
    int port = atol(s_port.c_str());

    // create the thread object
    reeltm_core::UDP_Thread udp(port);

    // start the listening thread in the background
    if ( udp.StartInternalThread()){
        std::cout << "Main thread started..." << std::endl;
    }

    // just loop and print out and data
    while (1){
        sleep(1);
        //for(int i=0;i<5;i++) std::cout << "\t" << udp.sensor_data[i];
        //std::cout << std::endl;
    }

    return 0;
}
// ---------------------------------------------------------------------------------------------------------------------
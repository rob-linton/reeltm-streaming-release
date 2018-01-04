//
// Created by rob on 18/12/17.
//

#ifndef REELTM_AGENT_CORE_INCLUDE_H
#define REELTM_AGENT_CORE_INCLUDE_H

#include <cstdlib>
#include <iostream>
#include <sstream>  		// parsing
#include <sys/socket.h>	    // for UDP
#include <netinet/in.h>	    // for UDP
#include <stdio.h>			// for File output
#include <sys/time.h>		// Time measurement
#include "strings.h"
#include "string.h"
#include <unistd.h>
#include <sys/types.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <pthread.h>

#include <sys/mman.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <math.h>
#include <vector>
#include <map>
#include <limits>

#include <thread>
#include <chrono>

#include <boost/endian/conversion.hpp>

#ifdef __cplusplus
# include <lua5.3/lua.hpp>
#else
# include <lua5.3/lua.h>
# include <lua5.3/lualib.h>
# include <lua5.3/lauxlib.h>
#endif

#define FD_VER "01.00"

// lock spin times
// the short loop will try 10 times at 1 millisecond intervals
// the long loop will try 10 times at 1 second intervals
// eg. the short loop will be attempted 10 times
#define LOOP_SHORT_COUNT 10
#define LOOP_SHORT_TIME 10

#define LOOP_LONG_COUNT 100
#define LOOP_LONG_TIME 1000000

#define LOCK_TIMEOUT	60000000


// small
#define FD_HASH_BUCKETS					99999
// medium
//#define FD_HASH_BUCKETS					999999

#define FD_HASH_FREELIST_RECORDS		100

#define FD_MURMURHASH_SEED				270269

#define FD_INIT_OK 270269
#define FD_INIT_NOT_OK -1

// error codes for the core layer
#define FD_CORE_ERROR_LOCK_TIMEOUT			-1000
#define FD_CORE_SHMEM_OPEN_ERROR			-1001
#define FD_CORE_SHMEM_MAP_ERROR				-1002
#define FD_CORE_INIT_FAIL					-1003
#define FD_CORE_SHMEM_EXISTS				-1004
#define FD_CORE_SHMEM_FAILED_TO_CREATE		-1005
#define FD_CORE_LOCKS_NOT_ALLOWED			-1006
#define FD_CORE_UNABLE_TO_DETACH_SHMEM		-1007
#define FD_CORE_UNABLE_TO_UNMAP_SHMEM		-1008
#define FD_CORE_UNABLE_TO_UNLINK_SHMEM		-1009
#define FD_CORE_SHMEM_DOES_NOT_EXIST		-1010
#define FD_CORE_UNABLE_TO_FTRUNCATE_MEM		-1011

#define FD_CORE_SHMEM_CREATE_WITH_0_SIZE	-1012
#define FD_CORE_SHMEM_NO_HEADER				-1013

#define FD_CORE_TRANSACTION_ID_SIZE			64


#define FD_CORE_60_SPACE "..................................................................................................."
#define FD_CORE_60_LINE  "---------------------------------------------------------------------------------------------------"
#define FD_CORE_PAD 70
#define FD_CORE_RAW "/dev"
#define FD_CORE_RAW_SUBSTRING 4
#define FD_CORE_TMP_RAW "/tmp/dev"
#define FD_CORE_TMP_RAW_SUBSTRING 8
#define FD_ERROR_MIME_TYPE "text/html"
#define FD_NO_MIME_TYPE		0


namespace reeltm_core {

    typedef char					t_name[256];
    typedef char					t_long_name[8192];
    typedef char					t_flag[1];
    typedef char					t_error_text[1000];
    typedef unsigned short int		t_mime_type;


    struct t_name_struct {
        t_name	name;
    };

    struct t_mime_type_token {
        reeltm_core::t_mime_type	num_value;
        std::string				    str_value;
    };
}



#endif //REELTM_AGENT_CORE_INCLUDE_H

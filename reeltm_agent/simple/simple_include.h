//
// Created by rob on 21/12/17.
//

#ifndef REELTM_AGENT_SIMPLE_INCLUDE_H
#define REELTM_AGENT_SIMPLE_INCLUDE_H


    #include "../core/core.h"


    // setup the defines here

    // this record has been deleted
    #define LIST_DELETED "D"
    // this record is a header record
    #define LIST_HEADER "H"
    // this record is a new blank record
    #define LIST_NEW_BLANK "B"
    // this record is a freelist record
    #define LIST_FREELIST "F"
    // this record has been added to the freelist
    #define LIST_IN_FREELIST "P"
    // this record has been deallocated from the storage pool
    #define LIST_DEALLOCATED "U"

    #define LIST_LOCKED "*"
    #define LIST_UNLOCKED " "

    #define LIST_GREATER_THAN	">"
    #define LIST_LESS_THAN		"<"
    #define LIST_EQUALS			"="

    #define FD_SIMPLE_UNABLE_TO_LOCK_STORAGE				-3001
    #define FD_SIMPLE_UNABLE_TO_ALLOCATE_STORAGE_PIECE		-3002
    #define FD_SIMPLE_STORAGE_NOT_INITILISED				-3003
    #define FD_SIMPLE_TIMEOUT_LOCKING_RECORD				-3004
    #define FD_SIMPLE_INSTANT_LOCK_FAILED					-3005

    #define FD_SIMPLE_LIST_ERROR_NO_FREELIST -2000
    #define FD_UNABLE_TO_LOCK_RECORD -2001
    #define FD_SIMPLE_LIST_TABLE_FULL -2003
    #define FD_SIMPLE_LIST_TOO_MANY_FREELIST_RECORDS -2004
    #define FD_SIMPLE_LIST_RECORD_SIZE_TOO_SMALL -2005
    #define FD_SIMPLE_LIST_NOT_ENOUGH_MEMORY_ALLOCATED -2006


    #define FD_SIMPLE_LIST_0_RECNO	-2007
    #define FD_SIMPLE_LIST_NULL_P_REC -2008

    #define FD_ERROR_GETTING_URL	-2009

    #define FD_SIMPLE_COULD_NOT_CREATE_SERVER_SOCKET	-2010
    #define FD_SIMPLE_COULD_NOT_BIND_TO_PORT			-2011
    #define FD_SIMPLE_COULD_NOT_LISTEN_TO_SOCKET		-2012
    #define FD_SIMPLE_COULD_NOT_WRITE_TO_SOCKET			-2013
    #define FD_SIMPLE_COULD_NOT_READ_FROM_SOCKET		-2014
    #define FD_SIMPLE_COULD_NOT_ACCEPT_SOCKET			-2015
    #define FD_SIMPLE_SOCKET_CLOSED_FROM_CLIENT			-2016
    #define FD_SIMPLE_COULD_NOT_CREATE_CLIENT_SOCKET	-2017

    #define FD_UNABLE_TO_UNLOCK_RECORD					-2018
    #define FD_UNABLE_TO_ATTACH_LOCK					-2019

    #define FD_SIMPLE_LIST_FAILED_MSYNC					-2020


namespace reeltm_simple {
    enum t_pool_type { IGNORED, STANDARD, POOL };

    #define FD_SIMPLE_STANDARD	"1"
    #define FD_SIMPLE_POOL		"2"
};


#endif //REELTM_AGENT_SIMPLE_INCLUDE_H

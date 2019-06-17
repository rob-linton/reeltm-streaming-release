//
// Created by rob on 27/12/17.
//

#ifndef REELTM_AGENT_LEVEL1_INCLUDE_H
#define REELTM_AGENT_LEVEL1_INCLUDE_H

#include "../complex/complex.h"

#define FD_LEVEL1_TOO_LONG					-5000

namespace reeltm_level1 {

	const unsigned short int PACKET_TYPE_INT8 = 0;
	const unsigned short int PACKET_TYPE_INT16 = 1;
	const unsigned short int PACKET_TYPE_INT32 = 2;
	const unsigned short int PACKET_TYPE_INT64 = 3;
	const unsigned short int PACKET_TYPE_STRING = 4;
	const unsigned short int PACKET_TYPE_BINARY = 5;

	#define PACKET_SIZE 1472
	#define PACKET_CACHE_NUM 9
	#define TABLE_SIZE 65535

	#define FD_ACTIVE_MIME_TYPE		    1
	#define FD_INACTIVE_MIME_TYPE		0


	//
	// memory aligned
	struct t_index {
		uint16_t pos;
		uint32_t data_tag;
		uint8_t data_type;
	};

	#pragma pack(1)
	// make sure these are packed as it is the wire transfer
	struct t_index_packed {
		uint16_t pos;
		uint32_t data_tag;
		uint8_t data_type;
	};

	#pragma pack(1)
	struct t_packet_index_pointer {
		uint16_t offset;
		uint16_t count;
	};
}
#endif //REELTM_AGENT_LEVEL1_INCLUDE_H

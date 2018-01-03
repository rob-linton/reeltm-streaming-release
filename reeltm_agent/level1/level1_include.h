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

	#define PACKET_SIZE 512
	#define PACKET_CACHE_NUM 9

	#define FD_ACTIVE_MIME_TYPE		    1
	#define FD_INACTIVE_MIME_TYPE		0

	struct t_packet_data {
		uint32_t pos;
		uint16_t data_type;
		uint16_t data_tag;
	};

	struct t_index {
		uint8_t pos;
		uint8_t tag_and_type;
	};

	struct t_packet_index_pointer {
		uint8_t offset;
		uint8_t count;
	};
}
#endif //REELTM_AGENT_LEVEL1_INCLUDE_H

//
// Created by rob on 27/12/17.
//

#ifndef REELTM_AGENT_PACKET_H
#define REELTM_AGENT_PACKET_H

#include "level1_include.h"

namespace reeltm_level1 {

	class packet {

	public:

		// constructors
		packet();
		virtual ~packet();

		void update_active_packet_to_inactive(std::string packet_name);
		std::string get_active_packet(bool lock, long force_ms);
		void unlock_meta_table();

		void attach_active_packet(std::string packet_name);
		long get_active_packet_timestamp(std::string packet_name);
		void add_index_to_packet(std::string packet_name);
		void send_packet(std::string packet_name, std::string host, std::string port);

		void add_data(void *data, int data_length, int type, int tag, std::string host, std::string port, int depth, int frame_rate);
		void send_numeric_64(int64_t data, int tag, std::string host, std::string port, int frame_rate);
		void send_numeric_32(int32_t data, int tag, std::string host, std::string port, int frame_rate);
		void send_numeric_16(int16_t data, int tag, std::string host, std::string port, int frame_rate);
		void send_numeric_8 (int8_t  data, int tag, std::string host, std::string port, int frame_rate);

		void flush_data(std::string host, std::string port);

		void send_string (std::string  data, int tag, std::string host, std::string port, int frame_rate);

		// add a chunk of shared memory (maps it and grabs the data)
		// do to

		// clean up shared memory packets
		void cleanup();

	private:
		// table object
		reeltm_complex::table *co_table;

		// meta table object
		reeltm_complex::table *co_meta_table;

		// storage object
		reeltm_simple::storage *co_storage;

		// misc object
		reeltm_core::misc *co_misc;

		// make sure the class is ready to use
		long c_init_ok;
	};
};


#endif //REELTM_AGENT_PACKET_H

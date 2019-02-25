//
// Created by rob on 27/12/17.
//

#include "packet.h"

namespace reeltm_level1 {

	// ----------------------------------------------------------------------------------------------------
	packet::packet()
	{
		co_table = new reeltm_complex::table();
		co_storage = new reeltm_simple::storage();
		co_meta_table = new reeltm_complex::table();
		co_misc = new reeltm_core::misc();

		c_init_ok = FD_INIT_NOT_OK;
	};
	// ----------------------------------------------------------------------------------------------------
	packet::~packet()
	{
		delete co_table;
		delete co_storage;
		delete co_meta_table;
		delete co_misc;
	};
	// ----------------------------------------------------------------------------------------------------
	std::string packet::get_active_packet(bool lock, long force_ms)
	{
		try {
			co_meta_table->attach_table("reeltm_meta", reeltm_simple::STANDARD);
		}
		catch (...) {
			co_meta_table->create_table("reeltm_meta", 100, sizeof(reeltm_core::t_name_struct),reeltm_simple::STANDARD, true, 100);

			// add the lock record
			long recno = co_meta_table->add_record(0, 0, 0, FD_NO_MIME_TYPE);
			co_meta_table->commit_record(recno);

			// add the 20 rotating cache records
			for (int i=1; i<= PACKET_CACHE_NUM; i++)
			{
				recno = co_meta_table->add_record(i, 0, 0, FD_INACTIVE_MIME_TYPE);
				co_meta_table->commit_record(recno);
			}
		}

		// now lock the meta table if we need to
		if (lock)
		{
			co_meta_table->lock(1, true);
		}

		// now loop through and find an active memory packet
		long rec_count = co_meta_table->get_max_records() - co_meta_table->get_free_records() - 1; // -1 for lock record

		long oldest_recno = 0;
		long oldest_ms = 999999999999999999;
		std::string oldest_name;

		for (int i = 2; i < rec_count + 2; i++)
		{
			reeltm_simple::list::t_list *p_rec = (reeltm_simple::list::t_list *)co_meta_table->findrec(i);

			// get the mime type and the ms
			int mime_type = p_rec->mime_type;
			long ms = p_rec->number;
			std::string name;
			name.append(p_rec->name);

			// is this an active one
			if (mime_type == FD_ACTIVE_MIME_TYPE)
			{
				// there is an active packet, so return it
				std::string packet_name;
				packet_name.append(p_rec->name);

				return packet_name;
			}
			else
			{
				// check the timestamp
				if (ms < oldest_ms)
				{
					oldest_ms = ms;
					oldest_recno = i;
					oldest_name = name;

				}
			}
		}

		//
		// if we got here there are currently no active packets
		//

		// get the timestamp in milliseconds
		long ms = co_misc->get_millisecs_since_epoch();

		reeltm_core::t_name name;
		std::string filename = "";

		// is there an exiting filename
		if (oldest_name == "") {

			// make a file name
			std::stringstream ss_filename;
			ss_filename << "reeltm_packet_" << ms;

			filename = ss_filename.str();
			strcpy(name, filename.c_str());
		}
		else
		{
			strcpy(name, oldest_name.c_str());
			filename = oldest_name;
			//std::cout << "Using oldest: " << oldest_name << std::endl;
		}

		// now update the oldest record
		if (force_ms == 0) {
			co_meta_table->update_record(oldest_recno, ms, &name, sizeof(name));
		}
		else
		{
			co_meta_table->update_record(oldest_recno, force_ms, &name, sizeof(name));
		}

		// and update the mimetype
		co_meta_table->update_record_mimetype(oldest_recno, FD_ACTIVE_MIME_TYPE);

		// and commit it
		co_meta_table->commit_record(oldest_recno);

		return filename;

	}
	// ----------------------------------------------------------------------------------------------------
	void packet::cleanup()
	{
		try {
			co_meta_table->attach_table("reeltm_meta", reeltm_simple::STANDARD);
		}
		catch (...) {
			// just exit as it's already cleaned up
		}


		// now loop through and find an active memory packet
		long rec_count = co_meta_table->get_max_records() - co_meta_table->get_free_records() - 1; // -1 for lock record

		for (int i = 2; i < rec_count + 2; i++)
		{
			reeltm_simple::list::t_list *p_rec = (reeltm_simple::list::t_list *)co_meta_table->findrec(i);

			// get the mime type and the ms
			int mime_type = p_rec->mime_type;
			long ms = p_rec->number;
			std::string packet_name;
			packet_name.append(p_rec->name);

			std::string packet_name_table = packet_name + "_table";
			std::string packet_name_storage = packet_name + "_storage";

			int storage_size = sizeof(reeltm_simple::storage::t_storage_header) + PACKET_SIZE;

			try {
				// attach it instead
				co_table->attach_table(packet_name_table.c_str(), reeltm_simple::STANDARD);
				co_table->destroy_table();

				// attach the storage (will create it if it doesn't already exist)
				co_storage->attach_storage((char *)packet_name_storage.c_str(), storage_size);
				co_storage->destroy_storage();
			}
			catch (...) {
				// do nothing as it's already deleted
			}
		}

		// now delete the metadb
		co_meta_table->destroy_table();

	}
	// ----------------------------------------------------------------------------------------------------
	long packet::get_active_packet_timestamp(std::string packet_name)
	{

		co_meta_table->attach_table("reeltm_meta", reeltm_simple::STANDARD);

		reeltm_core::t_name name;
		strcpy(name, packet_name.c_str());

		// find this record
		std::vector<long> recnos;

		co_meta_table->findrec(name, recnos);

		long recno = recnos.at(0);
		long ms = co_meta_table->get_record_number(recno);

		return ms;

	}
	// ----------------------------------------------------------------------------------------------------
	// attach to the meta table or create it if it does not exist
	void packet::update_active_packet_to_inactive(std::string packet_name)
	{
		// sanity check
		if (packet_name.length() > 255)
			co_misc->log_error("PACKET::UPDATE_ACTIVE_PACKET_TO_INACTIVE", FD_LEVEL1_TOO_LONG, true);

		// first attach to the meta table or create it
		try {
			co_meta_table->attach_table("reeltm_meta", reeltm_simple::STANDARD);
		}
		catch (...) {
			co_meta_table->create_table("reeltm_meta", 100, sizeof(reeltm_core::t_name_struct),reeltm_simple::STANDARD, true, 100);
		}


		reeltm_core::t_name name;
		strcpy(name, packet_name.c_str());

		// find this record
		std::vector<long> recnos;

		co_meta_table->findrec(name, recnos);

		// there will be only one
		long recno = recnos.at(0);

		// get the timestamp in milliseconds
		//long ms = co_misc->get_millisecs_since_epoch();

		//long ms = 0;

		// now update record 2
		co_meta_table->update_record_mimetype(recno, FD_INACTIVE_MIME_TYPE);
		//co_meta_table->update_record(recno, ms, &name, sizeof(name));

		// and commit it
		co_meta_table->commit_record(recno);

	}
	// ----------------------------------------------------------------------------------------------------
	// attach to the meta table or create it if it does not exist
	void packet::unlock_meta_table()
	{
		co_meta_table->attach_table("reeltm_meta", reeltm_simple::STANDARD);

		// unlock record 1
		co_meta_table->unlock(1);
	}
	// ----------------------------------------------------------------------------------------------------
	void packet::add_index_to_packet(std::string packet_name)
	{
		//reeltm_core::misc::show_test_static("ADDING INDEX TO", 0, packet_name.c_str());

		attach_active_packet(packet_name);

		// now construct the index to add to the bottom of the packet
		// this is an array of 2 bytes
		// the first byte is the offset of the piece of data
		// the second byte contains the tag and the data type

		// get the number of records in the table
		uint16_t rec_count = co_table->get_max_records() - co_table->get_free_records();


		// get the number of valid records in the list up front
		uint16_t valid_rec_count = 0;
		for (int i = 0; i < rec_count;i++) {
			reeltm_simple::list::t_list *p_rec = (reeltm_simple::list::t_list *)co_table->findrec(i+1);

			unsigned short int mime_type = p_rec->mime_type;
			if (mime_type != FD_ACTIVE_MIME_TYPE)
			{
				// ignore this record type
				continue;
			}
			else
			{
				valid_rec_count++;
			}
		}

		uint16_t valid_rec_count_net = valid_rec_count;
		if (reeltm_core::misc::requires_endian_conversion()) {
			valid_rec_count_net = boost::endian::endian_reverse(valid_rec_count);
		}

		// create an array of this size
		t_index_packed index[valid_rec_count];

		// now loop through the table and populate the index
		for (int i = 0; i < valid_rec_count;i++)
		{
			//t_index index_entry;
			t_index_packed packed_index_entry;


			reeltm_simple::list::t_list *p_rec = (reeltm_simple::list::t_list *)co_table->findrec(i+1);

			unsigned short int mime_type = p_rec->mime_type;
			if (mime_type != FD_ACTIVE_MIME_TYPE)
			{
				// ignore this record type
				continue;
			}

			t_index *p_packet_data = (t_index *) p_rec->name;

			uint16_t pos = p_packet_data->pos;
			uint16_t pos_net = pos;
			if (reeltm_core::misc::requires_endian_conversion()) {
				pos_net = boost::endian::endian_reverse(pos);
			}

			packed_index_entry.pos = pos_net;
			//co_misc->show_test("  OFFSET", p_packet_data->pos, "offset");


			uint16_t tag = p_packet_data->data_tag;
			uint8_t type = p_packet_data->data_type;

			uint16_t tag_net = tag;
			if (reeltm_core::misc::requires_endian_conversion()) {
				tag_net = boost::endian::endian_reverse(tag);
			}

			uint8_t type_net = type;
			if (reeltm_core::misc::requires_endian_conversion()) {
				type_net = boost::endian::endian_reverse(type);
			}


			packed_index_entry.data_tag = tag_net;
			packed_index_entry.data_type = type_net;

			// now add it to the index
			index[i] = packed_index_entry;
		}

		long tt = 1;

		// so now we should have a index to add to the end of the packet
		long offset = co_storage->get_storage_section(sizeof(index));

		// remove the storage header as we won't be sending that
		long adjusted_offset = offset - sizeof(reeltm_simple::storage::t_storage_header);

		//reeltm_core::misc::show_test_static("ADDING INDEX OFFSET", adjusted_offset, "OFFSET");
		//reeltm_core::misc::show_test_static("INDEX SIZE", sizeof(index), "bytes");

		int16_t uint16_offset = adjusted_offset;

		uint16_t offset_net = uint16_offset;
		if (reeltm_core::misc::requires_endian_conversion()) {
			offset_net = boost::endian::endian_reverse(uint16_offset);
		}

		void *p_rec = co_storage->findrec(offset);

		// now copy in the index
		memcpy(p_rec, &index, sizeof(index));

		// and update the offset at the start
		void *p_start_index = co_storage->get_storage_start();

		t_packet_index_pointer packet_index_pointer;

		packet_index_pointer.offset = offset_net;
		packet_index_pointer.count = valid_rec_count_net;

		//co_misc->show_test("  OFFSET", offset, "offset");
		co_misc->show_test("SENDING PACKET", rec_count, "records");

		memcpy(p_start_index, &packet_index_pointer, sizeof(packet_index_pointer));

	};
	// ----------------------------------------------------------------------------------------------------
	void packet::send_packet(std::string packet_name, std::string host, std::string port)
	{
		attach_active_packet(packet_name);

		int i_port = std::atoi(port.c_str());

		reeltm_core::comms *comms = new reeltm_core::comms(host.c_str(), i_port);

		void *p_rec = co_storage->findrec(0);
		long size = co_storage->get_used_space();

		comms->send(p_rec, size);

		// close the socket
		delete comms;

		//co_misc->show_test("SENDING PACKET OF SIZE", size, "bytes");
		//co_misc->show_test("SENDING " + packet_name, size, "bytes");

		// now that we have sent it, clear the memory structures
		co_storage->clear();

		// clear the table
		void *p_start = co_table->get_table_start();

		int record_size = co_table->get_record_size(sizeof(t_index), true);
		co_table->create_table(p_start, record_size, TABLE_SIZE, TABLE_SIZE);


	}
	// ----------------------------------------------------------------------------------------------------
	// attach to the active packet
	void packet::attach_active_packet(std::string packet_name)
	{
		std::string packet_name_table = packet_name + "_table";
		std::string packet_name_storage = packet_name + "_storage";

		int storage_size = sizeof(reeltm_simple::storage::t_storage_header) + PACKET_SIZE;

		try {
			// attach it instead
			co_table->attach_table(packet_name_table.c_str(), reeltm_simple::STANDARD);

			// attach the storage (will create it if it doesn't already exist)
			co_storage->attach_storage((char *)packet_name_storage.c_str(), storage_size);

		}
		catch (...) {

			// try to create the table
			//std::cout << "sizeof(t_packet_data) -> " << sizeof(t_packet_data) << std::endl;
			co_table->create_table(packet_name_table.c_str(), TABLE_SIZE, sizeof(t_index), reeltm_simple::STANDARD, true, TABLE_SIZE);

			// attach the storage (will create it if it doesn't already exist)
			co_storage->attach_storage((char *)packet_name_storage.c_str(), storage_size);

			// because this is a new packet, allocate the first 4 bytes
			co_storage->get_storage_section(sizeof(t_packet_index_pointer));

		}
	}
	// ----------------------------------------------------------------------------------------------------
	// add  piece of data to the packet
	// already in network byte order if an int
	void packet::add_data(void *data, int data_length, int type, int tag, std::string host, std::string port, int depth, int frame_rate)
	{
		// get the packet name and lock it
		std::string packet_name = get_active_packet(true, 0);

		//std::cout << "Using active packet " << packet_name << std::endl;

		//reeltm_core::misc::show_test_static("ADDING DATA TO", 0, packet_name.c_str());

		// now attach to the active packet
		attach_active_packet(packet_name);

		// check timestamps
		long ms = get_active_packet_timestamp(packet_name);
		long current_ms = co_misc->get_millisecs_since_epoch();

		long ms_elapsed = current_ms - ms;

		int ms_interval = 1000 / frame_rate;

		// get the space left in the pool
		int used_space = co_storage->get_used_space();
		int total_space = co_storage->get_total_space();

		//reeltm_core::misc::show_test_static("USED SPACE", used_space, "BYTES");
		//reeltm_core::misc::show_test_static("TOTAL SPACE", total_space, "BYTES");

		long free_space =  total_space - used_space;
		//reeltm_core::misc::show_test_static("FREE SPACE", free_space, "BYTES");

		//
		// get the index size
		//
		// get the number of valid records in the list up front
		uint16_t rec_count = co_table->get_max_records() - co_table->get_free_records();
		uint16_t valid_rec_count = 0;
		for (int i = 0; i < rec_count;i++) {
			reeltm_simple::list::t_list *p_rec = (reeltm_simple::list::t_list *)co_table->findrec(i+1);

			unsigned short int mime_type = p_rec->mime_type;
			if (mime_type != FD_ACTIVE_MIME_TYPE)
			{
				// ignore this record type
				continue;
			}
			else
			{
				valid_rec_count++;
			}
		}


		// get the index size (num records x 2bytes)
		long index_size_required = (valid_rec_count + 1) * sizeof(t_index);

		long total_size_required = data_length + index_size_required;

		//reeltm_core::misc::show_test_static("INDEX SIZE", index_size_required, "BYTES");
		//reeltm_core::misc::show_test_static("DATA SIZE", data_length, "BYTES");
		//reeltm_core::misc::show_test_static("TOTAL SIZE", total_size_required, "BYTES");

		// does this tag already exist in this frame?
		// find this record
		std::vector<long> recnos;

		co_table->findrec(tag, recnos);

		bool tag_exists = false;
		if (recnos.size() != 0 )
		{
			tag_exists = true;
			//reeltm_core::misc::show_test_static("EXISTS...DISCARDING DATA");

			//
			// this packet already
			// now unlock the packet
			//unlock_meta_table();

			//return;
		}

		//
		// check the conditions to send the packet
		//

		/*
		reeltm_core::misc::show_test_static("");
		reeltm_core::misc::show_test_static("TOTAL SIZE REQUIRE", total_size_required, "bytes");
		reeltm_core::misc::show_test_static("FREE SPACE", free_space, "bytes");
		reeltm_core::misc::show_test_static("TIME ELAPSED", ms_elapsed, "ms");
		reeltm_core::misc::show_test_static("INTERVAL", ms_interval, "ms");
		if (tag_exists)
			reeltm_core::misc::show_test_static("TAG EXISTS", 0, "TRUE");
		else
			reeltm_core::misc::show_test_static("TAG EXISTS", 0, "FALSE");
		reeltm_core::misc::show_test_static("");
		*/

		if (total_size_required <= free_space && ms_elapsed < ms_interval && !tag_exists)
		{
			//reeltm_core::misc::show_test_static("ADDING DATA", tag, "TAG");

			// 1. There IS enough space
			// 2. 20ms has NOT yet elapsed
			// 3. The tag does NOT already exist
			// 4. So...
			// 5.   Add the data

			// we have enough space, so allocate some
			long offset = co_storage->get_storage_section(data_length);

			// get a pointer to the start of this space
			void *p_storage = co_storage->findrec(offset);

			// copy the long into the storage location
			memcpy(p_storage, data, data_length);

			// create a table record
			t_index packet_data;

			// modify the offset as we wont be sending the storage header
			long new_offset = offset - sizeof(reeltm_simple::storage::t_storage_header);

			//reeltm_core::misc::show_test_static("ADDING DATA OFFSET", new_offset, "OFFSET");
			//reeltm_core::misc::show_test_static("OF SIZE", data_length, "BYTES");

			packet_data.pos = new_offset;
			packet_data.data_tag = tag;
			packet_data.data_type = type;

			// add a table record pointing to it's offset location in the storage location
			long recno = co_table->add_record(tag, &packet_data, sizeof(packet_data), FD_ACTIVE_MIME_TYPE);

			// now commit it
			co_table->commit_record(recno);

			// now unlock the packet
			unlock_meta_table();
		}
		else if (ms_elapsed < ms_interval && tag_exists)
		{
			//reeltm_core::misc::show_test_static("DISCARDING DATA", tag, "TAG");

			// 1. 20ms has NOT yet elapsed
			// 2. The tag DOES already exist
			// 3. So...
			// 4.   Unlock the table and exit

			// now unlock the packet
			unlock_meta_table();

			return;

		}
		else if (total_size_required > free_space && ms_elapsed < ms_interval && !tag_exists)
		{

			//reeltm_core::misc::show_test_static("ADDING DATA IN MULTIPLE PACKETS", ms_elapsed, "ms");

			// 1. There is NOT enough space
			// 2. 20ms has NOT yet elapsed
			// 3. The tag does NOT already exist
			// 4. So...
			// 5.   Make the packet inactive
			// 6.   Make a new active packet with the timestamp of the old packet
			// 7.   Copy the table data from the old packet to the new packet maerking the old records somehow
			// 5.   Send the old packet
			// 6.   Add the data

			// get a list of all of the existing tags
			//std::vector<long> existing_tags;
			std::map<long,long> existing_tags_map;

			// loop through the table
			long current_records = co_table->get_max_records() - co_table->get_free_records();
			long hwm = co_table->get_high_water_mark();
			for (int i = 1;i <= current_records; i++)
			{
				long tag = co_table->get_record_number(i);

				existing_tags_map[tag] = 0;

				//existing_tags.push_back(tag);
			}

			// now send the packet
			update_active_packet_to_inactive(packet_name);

			add_index_to_packet(packet_name);
			send_packet(packet_name, host, port);

			// get a new packet name
			std::string new_packet_name = get_active_packet(false, ms);

			// now attach to the active packet
			attach_active_packet(new_packet_name);

			// create a dummy table record
			t_index packet_data;

			packet_data.pos = 0;
			packet_data.data_tag = 0;
			packet_data.data_type = 0;

			// now add the existing records
			std::map<long, long>::iterator it;
			for ( it = existing_tags_map.begin(); it != existing_tags_map.end(); it++ )
			{
				/*
				std::cout << it->first  // string (key)
				          << ':'
				          << it->second   // string's value
				          << std::endl ;
				*/
				long tag = it->first;

				long recno = co_table->add_record(tag, &packet_data, sizeof(packet_data), FD_INACTIVE_MIME_TYPE);

				// now commit it
				co_table->commit_record(recno);
			}

			//reeltm_core::misc::show_test_static("EXISTING TAGS", existing_tags_map.size(), "count");

			// now unlock the packet
			unlock_meta_table();

			// **** REENTRANT ***
			// after we have sent this packet off now call this again to insert the data we didn't do because we
			// sent the packet instead
			if (depth <= 10) {
				depth++;
				add_data(data, data_length, type, tag, host, port, depth, frame_rate);
			}

			//reeltm_core::misc::show_test_static("FULL...DISCARDING DATA");

		}
		else if (ms_elapsed > ms_interval && tag_exists)
		{
			//reeltm_core::misc::show_test_static("SENDING PACKET, TAG EXISTS", ms_elapsed, "ms");

			// 1. 20ms HAS elapsed
			// 2. The tag DOES already exist
			// 3. So...
			// 4.   Send the packet


			//
			// we are outside of our 20 or 48 fps buffer, so send the packet of information
			//

			// so the packet is still locked at this point
			// so we can straight away wipe the packet name and unlock it for someone else
			update_active_packet_to_inactive(packet_name);
			unlock_meta_table();

			// now that the system is free for others we need to send this packet
			// so first add the index on the end
			add_index_to_packet(packet_name);
			send_packet(packet_name, host, port);
		}
		else
		{

			// 1. 20ms HAS elapsed
			// 2. The tag DOES NOT already exist
			// 3. So...
			// 4.   Send the packet
			// 5.   Add the data (by being reentrant to this function)

			//reeltm_core::misc::show_test_static("SENDING PACKET", ms_elapsed, "ms");
			//
			// we are outside of our 20 or 48 fps buffer, so send the packet of information
			//

			// so the packet is still locked at this point
			// so we can straight away wipe the packet name and unlock it for someone else
			update_active_packet_to_inactive(packet_name);
			unlock_meta_table();

			// now that the system is free for others we need to send this packet
			// so first add the index on the end
			add_index_to_packet(packet_name);
			send_packet(packet_name, host, port);

			// **** REENTRANT ***
			// after we have sent this packet off now call this again to insert the data we didn't do because we
			// sent the packet instead
			if (depth <= 10) {
				depth++;
				add_data(data, data_length, type, tag, host, port, depth, frame_rate);
			}
		}
	}
	// ----------------------------------------------------------------------------------------------------
	// add  piece of data to the packet
	// already in network byte order if an int
	void packet::flush_data(std::string host, std::string port)
	{
		// get the packet name and lock it
		std::string packet_name = get_active_packet(true, 0);

		//std::cout << "Using active packet " << packet_name << std::endl;

		// now attach to the active packet
		attach_active_packet(packet_name);

		// so the packet is still locked at this point
		// so we can straight away wipe the packet name and unlock it for someone else
		update_active_packet_to_inactive(packet_name);
		unlock_meta_table();

		// now that the system is free for others we need to send this packet
		// so first add the index on the end
		add_index_to_packet(packet_name);
		send_packet(packet_name, host, port);

	}
	// ----------------------------------------------------------------------------------------------------
	// add  piece of data to the packet
	void packet::send_numeric_64(int64_t data, int tag, std::string host, std::string port, int frame_rate)
	{
		void *p_data;
		int data_length;

		if (reeltm_core::misc::requires_endian_conversion()) {

			int64_t  reversed_data;

			reversed_data = boost::endian::endian_reverse(data);

			p_data = &reversed_data;
			data_length = sizeof(reversed_data);

		} else
		{
			p_data = &data;
			data_length = sizeof(data);
		}

		add_data(p_data, data_length, PACKET_TYPE_INT64, tag, host, port, 0, frame_rate);
	}
	// ----------------------------------------------------------------------------------------------------
	// add  piece of data to the packet
	void packet::send_numeric_32(int32_t data, int tag, std::string host, std::string port, int frame_rate)
	{
		void *p_data;
		int data_length;

		if (reeltm_core::misc::requires_endian_conversion()) {

			int32_t  reversed_data;

			reversed_data = boost::endian::endian_reverse(data);

			p_data = &reversed_data;
			data_length = sizeof(reversed_data);

		} else
		{
			p_data = &data;
			data_length = sizeof(data);
		}



		add_data(p_data, data_length, PACKET_TYPE_INT32, tag, host, port, 0, frame_rate);
	}
	// ----------------------------------------------------------------------------------------------------
	// add  piece of data to the packet
	void packet::send_numeric_16(int16_t data, int tag, std::string host, std::string port, int frame_rate)
	{
		void *p_data;
		int data_length;

		if (reeltm_core::misc::requires_endian_conversion()) {

			int16_t  reversed_data;

			reversed_data = boost::endian::endian_reverse(data);

			p_data = &reversed_data;
			data_length = sizeof(reversed_data);

		} else
		{
			p_data = &data;
			data_length = sizeof(data);
		}

		add_data(p_data, data_length, PACKET_TYPE_INT16, tag, host, port, 0, frame_rate);
	}
	// ----------------------------------------------------------------------------------------------------
	// add  piece of data to the packet
	void packet::send_numeric_8(int8_t data, int tag, std::string host, std::string port, int frame_rate)
	{
		void *p_data;
		int data_length;

		if (reeltm_core::misc::requires_endian_conversion()) {

			int8_t  reversed_data;

			reversed_data = boost::endian::endian_reverse(data);

			p_data = &reversed_data;
			data_length = sizeof(reversed_data);

		} else
		{
			p_data = &data;
			data_length = sizeof(data);
		}

		add_data(p_data, data_length, PACKET_TYPE_INT8, tag, host, port, 0, frame_rate);
	}
	// ----------------------------------------------------------------------------------------------------
	// add  piece of data to the packet
	void packet::send_string (std::string  data, int tag, std::string host, std::string port, int frame_rate)
	{
		void *p_data;
		int data_length;

		p_data = (char *)data.c_str();
		data_length = data.length();

		add_data(p_data, data_length, PACKET_TYPE_STRING, tag, host, port, 0, frame_rate);
	}
	// ----------------------------------------------------------------------------------------------------

}
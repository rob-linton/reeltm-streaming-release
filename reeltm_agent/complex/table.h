//
// Created by rob on 27/12/17.
//

#ifndef REELTM_AGENT_TABLE_H
#define REELTM_AGENT_TABLE_H

#include "complex.h"

namespace reeltm_complex {
	
	class table {

	public:

		// constructors
		table();
		virtual ~table();

		// create a table
		void create_table(const reeltm_core::t_name name, long num_rows, long variable_key_size, reeltm_simple::t_pool_type POOL_TYPE, bool locks, long freelist_records);

		// create a table when space has been allocated externally
		void create_table(void *p_start, long record_size, long num_rows, long freelist_records);

		// attach the table if we know it already exists
		void attach_table(const reeltm_core::t_name name, reeltm_simple::t_pool_type POOL_TYPE);

		// attach the table if we know it already exists and all we have is a pointer
		void attach_table(void *p_start);

		// get the size of the table
		long get_table_size(long num_rows, long record_size, long freelist_records);

		// get the size of the record
		long get_record_size(long variable_key_size, bool locks);

		// detach it from my process space
		void detach_table();

		// destory the table in memory
		void destroy_table ();

		// add a record to the table and return it's recno
		long add_record(long number, void *p_data, long data_size, const reeltm_core::t_mime_type mime_type);

		// commit a record
		void commit_record(long recno);

		// delete a record from the table
		void delete_record(long recno, bool force);

		// check if a record is already deleted
		bool is_deleted(long recno);

		// update a record in the table
		void update_record(long recno, long number, void *p_data, long data_size);
		void update_record(long recno, void *p_data, long data_size);
		void update_record(long recno, long number);

		void update_record_mimetype(long recno, reeltm_core::t_mime_type mime_type);
		reeltm_core::t_mime_type get_record_mimetype(long recno);

		long get_record_number(long recno);

		// find a record in the table using the *char name field and return the recno to it
		// we dont need the size of it as we already know it
		void findrec(char *name, long offset, std::vector<long> &recnos);
		void findrec(char *name, std::vector<long> &recnos);

		// find a record in the table using the number and return the recno
		void findrec(long number, long offset, std::vector<long> &recnos);
		void findrec(long number, const char *findfunction, long offset, std::vector<long> &recnos);
		void findrec(long number, std::vector<long> &recnos);

		// get a pointer to a record based on its recno
		void *findrec(long recno);

		// get a pointer to a place in the varible field based on the passed in offset
		// only if it is not deleted
		void *findrec_valid(long recno, long offset);

		// get a pointer to a place in the varible field based on the passed in offset
		void *findrec(long recno, long offset);

		// get a high record count
		long get_high_water_mark();

		// get the current variable record size
		long get_variable_record_size();

		// update the variable_record_size
		void set_variable_record_size(long record_size);

		// lock
		void lock(long reco, bool wait);

		// unlock
		void unlock(long recno);

		// cleanup table
		void cleanup_table(reeltm_core::t_name name);

		// get some info on the table
		void *get_table_start();
		long get_table_size();
		long get_free_records();
		long get_max_records();

		// get some info on the record flag
		void get_flag(long recno, reeltm_core::t_flag p_flag);

		// get some info on the lock flag
		void get_lock_flag(long recno, reeltm_core::t_flag p_flag);

		// is it ok
		bool init_ok();



	private:
		// extend the shmem if we need to
		//void extend_table_next_extent();

		// list object
		reeltm_simple::list *co_list;

		// shmem object
		reeltm_core::shared_memory *co_shmem;

		// make sure the class is ready to use
		long c_init_ok;
		
	};
};


#endif //REELTM_AGENT_TABLE_H

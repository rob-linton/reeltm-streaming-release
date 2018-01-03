//
// Created by rob on 27/12/17.
//

#include "table.h"

namespace reeltm_complex {

	// ----------------------------------------------------------------------------------------------------
	table::table()
	{
		co_list = new reeltm_simple::list();
		co_shmem = new reeltm_core::shared_memory();

		c_init_ok = FD_INIT_NOT_OK;

		//std::cout << "TABLE" << std::endl;

	};
	// ----------------------------------------------------------------------------------------------------
	table::~table()
	{
		delete co_list;
		delete co_shmem;

		//std::cout << "~TABLE" << std::endl;
	};
	// ----------------------------------------------------------------------------------------------------
	void *table::get_table_start()
	{
		void *p_start;

		p_start = co_list->get_list_start();

		return p_start;
	};
	// ----------------------------------------------------------------------------------------------------
	long table::get_table_size()
	{
		long size;

		size = co_list->get_list_size();

		return size;
	};
	// ----------------------------------------------------------------------------------------------------
	long table::get_free_records()
	{
		long free_count;

		free_count = co_list->get_free_records();

		return free_count;
	};
	// ----------------------------------------------------------------------------------------------------
	long table::get_max_records()
	{
		long max_count;

		max_count = co_list->get_max_records();

		return max_count;
	};
	// ----------------------------------------------------------------------------------------------------
	void table::cleanup_table(reeltm_core::t_name name)
	{
		// cleanup the table
		co_shmem->cleanup_shared_memory(name);
	};
	// ----------------------------------------------------------------------------------------------------
	long table::get_table_size(long num_rows, long record_size, long freelist_records)
	{
		long shmem_size;

		// get the size of the shared memory required
		shmem_size = co_list->calc_memory_required(record_size, num_rows, freelist_records);

		// now return it
		return shmem_size;

	};
	// ----------------------------------------------------------------------------------------------------
	long table::get_record_size(long variable_key_size, bool locks)
	{
		long record_size;
		double remainder;

		// first make sure the variable key size is a multiple of 8 bytes
		remainder = variable_key_size % 8;

		// if there is a bit left over then round up to a multiple of 8
		if (remainder != 0)
		{
			// the variable key size is not an even number of 8 bytes
			// so round up
			variable_key_size = variable_key_size + remainder;
		};

		if (locks)
		{
			// calculate the record size based on the size of the variable key size
			record_size = sizeof(reeltm_simple::list::t_list) + variable_key_size;
		}
		else
		{
			// calculate the record size based on the size of the variable key size
			record_size = sizeof(reeltm_simple::list::t_list_nolocks) + variable_key_size;
		};

		// now return it
		return record_size;

	};
	// ----------------------------------------------------------------------------------------------------
	void table::get_flag(long recno, reeltm_core::t_flag p_flag)
	{
		void *p_rec;

		// first get a pointer
		p_rec = findrec(recno);

		co_list->get_flag(p_rec, p_flag);
	};
	// ----------------------------------------------------------------------------------------------------
	void table::get_lock_flag(long recno, reeltm_core::t_flag p_flag)
	{
		void *p_rec;

		// first get a pointer
		p_rec = findrec(recno);

		co_list->get_lock_flag(p_rec, p_flag);
	};
	// ----------------------------------------------------------------------------------------------------
	// create a table
	void table::create_table(const reeltm_core::t_name name, long num_rows, long variable_key_size, reeltm_simple::t_pool_type POOL_TYPE, bool locks, long freelist_records)
	{
		long shmem_size;
		long record_size;
		int r1;
		void *p_shmem_start;
		int returnval;
		//reeltm_core::t_name_struct parsed_name;

		// get the record size
		record_size = get_record_size(variable_key_size, locks);

		// get the size of the shared memory required
		shmem_size = get_table_size(num_rows, record_size, freelist_records);

		// create the shared memory object
		r1 = co_shmem->attach_shared_memory(name, shmem_size, true, true);

		p_shmem_start = co_shmem->get_data_start();

		returnval = co_list->create_list(p_shmem_start, record_size, num_rows, freelist_records);

		if (returnval != 0)
			reeltm_core::misc::log_error("TABLE:CREATE_TABLE", FD_COMPLEX_UNABLE_TO_ALLOCATE_LIST, true);

		// now set the init 
		c_init_ok = FD_INIT_OK;

	};
	// ----------------------------------------------------------------------------------------------------
	void table::create_table(void *p_start, long record_size, long num_rows, long freelist_records)
	{
		int returnval;

		returnval = co_list->create_list(p_start, record_size, num_rows, freelist_records);

		if (returnval != 0)
			reeltm_core::misc::log_error("TABLE:CREATE_TABLE", FD_COMPLEX_UNABLE_TO_ALLOCATE_LIST, true);

		// now set the init 
		c_init_ok = FD_INIT_OK;

	};
	// ----------------------------------------------------------------------------------------------------
	// attach the table if we know it already exists
	void table::attach_table(const reeltm_core::t_name name, reeltm_simple::t_pool_type POOL_TYPE)
	{
		//reeltm_simple::list::t_list_header *p_list_header;	
		void *p_start;

		// attach the shared memory
		p_start = co_shmem->attach_shared_memory(name, true);
		//std::cout << "p_start: " << p_start << std::endl;

		// if the shared memory does not exist then a nul is returned, so exit
		if (p_start <= NULL)
		{
			//reeltm_core::misc::log_error("TABLE:ATTACH_TABLE", FD_COMPLEX_TABLE_DOES_NOT_EXIST, true);
			throw FD_COMPLEX_TABLE_DOES_NOT_EXIST;
		}
		// now attach the list at the shmem start
		co_list->attach_list(p_start);

		c_init_ok = FD_INIT_OK;

	};
	// ----------------------------------------------------------------------------------------------------
	void table::attach_table(void *p_start)
	{
		// now attach the list at the shmem start
		co_list->attach_list(p_start);

		c_init_ok = FD_INIT_OK;
	};
	// ----------------------------------------------------------------------------------------------------
	// detach it from my process space
	void table::detach_table()
	{
		// detach the shmem and invalidate the two objects
		// if there was no shmem attached as part of this class then the detach will exit
		co_shmem->detach_shared_memory();

		// invalidate the list
		co_list->destroy_list();

		c_init_ok = FD_INIT_NOT_OK;
	};
	// ----------------------------------------------------------------------------------------------------
	// destroy the table in memory
	void table::destroy_table ()
	{
		// detach the shmem and invalidate the two objects
		co_shmem->destroy_shared_memory();
		co_list->destroy_list();

		c_init_ok = FD_INIT_NOT_OK;
	};
	// ----------------------------------------------------------------------------------------------------
	// add a record to the table and return it's recno
	long table::add_record(long number, void *p_data, long data_size, const reeltm_core::t_mime_type mime_type)
	{
		reeltm_simple::list::t_list *p_rec;
		long list_variable_record_size;
		long recno;

		// make sure we have initilised the object
		if (! init_ok())
			reeltm_core::misc::log_error("TABLE:ADD_RECORD", FD_COMPLEX_INIT_NOT_OK, true);

		// get the variable record size
		list_variable_record_size = co_list->get_data_size();

		// first make sure the data is not bigger than the space allocated for it
		if (data_size > list_variable_record_size)
			reeltm_core::misc::log_error("TABLE:ADD_RECORD", FD_COMPLEX_DATA_TOO_BIG, true);

		// add the record and return the pointer
		p_rec = (reeltm_simple::list::t_list *)co_list->addrec(mime_type);

		// check if we have run out of records
		if (p_rec == NULL)
		{
			// we have run out of records, so raise an error
			reeltm_core::misc::log_error("TABLE:ADD_RECORD", FD_COMPLEX_TABLE_UNABLE_TO_ALLOCATE_RECORD, true);
		}

		// now set the number
		p_rec->number = number;

		// now set the name
		if (data_size != 0)
			memcpy(p_rec->name, p_data, data_size);

		// now commit it
		//co_list->commit_rec(p_rec, FD_COMPLEX_LIST_RECORD);

		// get its recno
		recno = co_list->findrec(p_rec);

		// and return it
		return recno;

	};
	// ----------------------------------------------------------------------------------------------------
	void table::commit_record(long recno)
	{
		void *p_rec;

		// get the p_rec
		p_rec = findrec(recno);

		// make sure it isn't null
		if (p_rec == NULL)
			reeltm_core::misc::log_error("TABLE:COMMIT_RECORD", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);

		//std::cout << "committing record " << recno << "\n";

		// now commit it
		co_list->commit_rec(p_rec, FD_COMPLEX_LIST_RECORD);



	};
	// ----------------------------------------------------------------------------------------------------
	// delete a record from the table
	void table::delete_record(long recno, bool force)
	{
		int retval;
		reeltm_simple::list::t_list *p_rec;

		// make sure we have initilised the object
		if (! init_ok())
			reeltm_core::misc::log_error("TABLE:DELETE_RECORD", FD_COMPLEX_INIT_NOT_OK, true);

		// first get a pointer to it
		p_rec = (reeltm_simple::list::t_list *)co_list->findrec(recno);

		// check the return value and exit if it does not exist
		if (p_rec == NULL)
			reeltm_core::misc::log_error("TABLE:DELETE_RECORD", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);

		// make sure it hasn't already been deleted
		if (strcmp( LIST_DELETED, p_rec->flag) == 0 && !force)
		{
			reeltm_core::misc::log_error("TABLE:DELETE_RECORD", FD_COMPLEX_RECORD_HAS_BEEN_DELETED, true);
		}

		// now delete it
		retval = co_list->delrec(p_rec);

		// check the return value
		if (retval != 0)
			reeltm_core::misc::log_error("TABLE:DELETE_RECORD", retval, FD_COMPLEX_UNABLE_TO_DELETE_RECORD, true);


	};
	// ----------------------------------------------------------------------------------------------------
	bool table::is_deleted(long recno)
	{
		reeltm_simple::list::t_list *p_rec;

		// make sure we have initilised the object
		if (! init_ok())
			reeltm_core::misc::log_error("TABLE:IS_DELETED", FD_COMPLEX_INIT_NOT_OK, true);

		// first get a pointer to it
		p_rec = (reeltm_simple::list::t_list *)co_list->findrec(recno);

		// check the return value and exit if it does not exist
		if (p_rec == NULL)
			reeltm_core::misc::log_error("TABLE:IS_DELETED", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);

		// make sure it hasn't already been deleted
		if (strcmp( LIST_DELETED, p_rec->flag) == 0)
			return true;
		else
			return false;
	};
	// ----------------------------------------------------------------------------------------------------
	// update a record in the table
	void table::update_record(long recno, long number, void *p_data, long data_size)
	{
		reeltm_simple::list::t_list *p_rec;
		long list_variable_record_size;

		// make sure we have initilised the object
		if (! init_ok())
			reeltm_core::misc::log_error("TABLE:UPDATE_RECORD", FD_COMPLEX_INIT_NOT_OK, true);

		// get the variable record size
		list_variable_record_size = co_list->get_data_size();

		// first make sure the data is not bigger than the space allocated for it
		if (data_size > list_variable_record_size)
			reeltm_core::misc::log_error("TABLE:UPDATE_RECORD", FD_COMPLEX_DATA_TOO_BIG, true);

		// first get the p_rec
		p_rec = (reeltm_simple::list::t_list *)co_list->findrec(recno);

		// check the return value and exit if it does not exist
		if (p_rec == NULL)
			reeltm_core::misc::log_error("TABLE:UPDATE_RECORD", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);

		// make sure it hasn't already been deleted
		if (strcmp( LIST_DELETED, p_rec->flag) == 0)
			reeltm_core::misc::log_error("TABLE:UPDATE_RECORD", FD_COMPLEX_RECORD_HAS_BEEN_DELETED, true);

		//std::cout << "locking record in update_record " << recno << "\n";

		// lock the record, wait but dont init
		co_list->lock(p_rec, true, false);

		// now update the name
		memcpy(p_rec->name, p_data, data_size);

		// and update the number
		p_rec->number = number;

		// and unlock it
		co_list->unlock(p_rec);

	};

	// ----------------------------------------------------------------------------------------------------
	// update a record in the table
	void table::update_record(long recno, void *p_data, long data_size)
	{
		reeltm_simple::list::t_list *p_rec;
		long list_variable_record_size;

		// make sure we have initilised the object
		if (! init_ok())
			reeltm_core::misc::log_error("TABLE:UPDATE_RECORD", FD_COMPLEX_INIT_NOT_OK, true);

		// get the variable record size
		list_variable_record_size = co_list->get_data_size();

		// first make sure the data is not bigger than the space allocated for it
		if (data_size > list_variable_record_size)
			reeltm_core::misc::log_error("TABLE:UPDATE_RECORD", FD_COMPLEX_DATA_TOO_BIG, true);

		// first get the p_rec
		p_rec = (reeltm_simple::list::t_list *)co_list->findrec(recno);

		// check the return value and exit if it does not exist
		if (p_rec == NULL)
			reeltm_core::misc::log_error("TABLE:UPDATE_RECORD", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);

		// make sure it hasn't already been deleted
		if (strcmp( LIST_DELETED, p_rec->flag) == 0)
			reeltm_core::misc::log_error("TABLE:UPDATE_RECORD", FD_COMPLEX_RECORD_HAS_BEEN_DELETED, true);

		//std::cout << "locking record in update_record II " << recno << "\n";

		// lock the record, wait but dont init
		co_list->lock(p_rec, true, false);

		//  zero out the record
		memset(p_rec->name, 0, co_list->get_data_size());

		// now update the name
		memcpy(p_rec->name, p_data, data_size);

		// now unlock it
		co_list->unlock(p_rec);

	};
	// ----------------------------------------------------------------------------------------------------
	// update a record in the table
	void table::update_record(long recno, long number)
	{
		reeltm_simple::list::t_list *p_rec;

		// make sure we have initilised the object
		if (! init_ok())
			reeltm_core::misc::log_error("TABLE:UPDATE_RECORD", FD_COMPLEX_INIT_NOT_OK, true);

		// first get the p_rec
		p_rec = (reeltm_simple::list::t_list *)co_list->findrec(recno);

		// check the return value and exit if it does not exist
		if (p_rec == NULL)
			reeltm_core::misc::log_error("TABLE:UPDATE_RECORD", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);

		// make sure it hasn't already been deleted
		if (strcmp( LIST_DELETED, p_rec->flag) == 0)
			reeltm_core::misc::log_error("TABLE:UPDATE_RECORD", FD_COMPLEX_RECORD_HAS_BEEN_DELETED, true);

		//std::cout << "locking record in update_record III " << recno << "\n";

		// lock the record, wait but dont init
		co_list->lock(p_rec, true, false);

		// now update the number
		p_rec->number = number;

		// now unlock it
		co_list->unlock(p_rec);

	};
	// ----------------------------------------------------------------------------------------------------
	void table::findrec(const long number, std::vector<long> &recnos)
	{
		findrec(number, -1, recnos);
	};
	// ----------------------------------------------------------------------------------------------------
	// find a record in the table using the number and return the recnos that match
	void table::findrec(const long number, long offset, std::vector<long> &recnos)
	{
		findrec(number, LIST_EQUALS, offset, recnos);
	}
	// ----------------------------------------------------------------------------------------------------
	// find a record in the table using the number and return the recnos that match
	void table::findrec(const long number, const char *findfunction, long offset, std::vector<long> &recnos)
	{
		void *p_rec = NULL;
		long recno;

		// make sure we have initilised the object
		if (! init_ok())
			reeltm_core::misc::log_error("TABLE:FINDREC", FD_COMPLEX_INIT_NOT_OK, true);

		// now loop through the list getting all of the recnos
		while (true)
		{
			// need to do some indexing here
			p_rec = co_list->findrec(FD_COMPLEX_LIST_RECORD, number, findfunction, p_rec, offset);

			// if null then exit
			if (p_rec == NULL)
				return;

			// get the recno
			recno = co_list->findrec(p_rec);

			// add it to the vector
			recnos.push_back(recno);
		}

	};
	// ----------------------------------------------------------------------------------------------------
	long table::get_high_water_mark()
	{
		long hwm;

		// get the high water mark
		hwm = co_list->c_high_water_mark();

		// return it
		return hwm;

	};
	// ----------------------------------------------------------------------------------------------------
	void table::set_variable_record_size(long record_size)
	{
		// set the data size
		co_list->set_data_size(record_size);
	};
	// ----------------------------------------------------------------------------------------------------
	long table::get_variable_record_size()
	{
		long record_size;

		// get the variable size
		record_size = co_list->get_data_size();

		return record_size;
	};
	// ----------------------------------------------------------------------------------------------------
	// find a record in the table using the *char name field and return the recno to it
	void table::findrec(char *name, std::vector<long> &recnos)
	{
		findrec(name, 0, recnos);
	};
	// ----------------------------------------------------------------------------------------------------
	// find a record in the table using the *char name field and return the recno to it
	void table::findrec(char *name, long offset, std::vector<long> &recnos)
	{
		void *p_rec = NULL;
		long recno;

		// make sure we have initilised the object
		if (! init_ok())
			reeltm_core::misc::log_error("TABLE:FINDREC", FD_COMPLEX_INIT_NOT_OK, true);

		while (true)
		{
			// need to do some indexing here
			p_rec = co_list->findrec(FD_COMPLEX_LIST_RECORD, name, p_rec, offset);

			// if null then exit
			if (p_rec == NULL)
				return;

			// get the recno
			recno = co_list->findrec(p_rec);

			// now add it to the vector
			recnos.push_back(recno);
		}

	};
	// ----------------------------------------------------------------------------------------------------	
	void *table::findrec(long recno)
	{
		void *p_rec;

		p_rec = co_list->findrec(recno);

		return p_rec;
	};
	// ----------------------------------------------------------------------------------------------------	
	void *table::findrec_valid(long recno, long offset)
	{
		//void *p_rec;
		void *p_name;
		void *p_record_offset;
		reeltm_simple::list::t_list *p_list;

		// get a pointe to the list record
		p_list = (reeltm_simple::list::t_list *) findrec(recno);

		// check the record type, if it is not an R then ignore it
		if ( strncmp(p_list->flag, FD_COMPLEX_LIST_RECORD, 1) == 0 )
		{
			// it is a valid record
			// now add the offset

			p_name = &p_list->name;

			// now set the offset
			p_record_offset = (char *)p_name + offset;

			// now return it
			return p_record_offset;

		};

		// else return a NUL
		return NULL;


	};
	// ----------------------------------------------------------------------------------------------------	
	void *table::findrec(long recno, long offset)
	{
		//void *p_rec;
		void *p_name;
		void *p_record_offset;
		reeltm_simple::list::t_list *p_list;

		// get a pointer to the list record
		p_list = (reeltm_simple::list::t_list *) findrec(recno);

		// it is a valid record
		// now add the offset

		p_name = &p_list->name;

		// now set the offset
		p_record_offset = (char *)p_name + offset;

		// now return it
		return p_record_offset;


	};

	// ----------------------------------------------------------------------------------------------------	
	// lock
	void table::lock(long recno, bool wait)
	{
		void *p_rec;
		int retval;

		// get a pointer to the recno
		p_rec = co_list->findrec(recno);

		// exit if not found
		if (p_rec == NULL)
			reeltm_core::misc::log_error("TABLE:LOCK", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);

		//std::cout << "locking record in table::lock " << recno << "\n";

		// now lock it
		retval = co_list->lock(p_rec, wait, false);

		// exit if not found
		if (retval != 0)
			//reeltm_core::misc::log_error("TABLE:LOCK", FD_COMPLEX_UNABLE_TO_LOCK_RECORD, true);
			throw FD_COMPLEX_UNABLE_TO_LOCK_RECORD;


	};
	// ----------------------------------------------------------------------------------------------------	
	// unlock
	void table::unlock(long recno)
	{
		void *p_rec;
		int retval;

		// get a pointer to the recno
		p_rec = co_list->findrec(recno);

		// exit if not found
		if (p_rec == NULL)
			reeltm_core::misc::log_error("TABLE:UNLOCK", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);

		//std::cout << "UNLOCK table:unlock record in table::unlock " << recno << "\n";

		// now unlock it
		retval = co_list->unlock(p_rec);

		// exit if not found
		if (retval != 0)
			reeltm_core::misc::log_error("TABLE:UNLOCK", FD_COMPLEX_UNABLE_TO_UNLOCK_RECORD, true);

	};
	// ----------------------------------------------------------------------------------------------------	
	void table::update_record_mimetype(long recno, reeltm_core::t_mime_type mime_type)
	{
		reeltm_simple::list::t_list *p_rec;

		// get a pointer to the record
		p_rec = (reeltm_simple::list::t_list *)findrec(recno);

		// now set it
		p_rec->mime_type = mime_type;

	};
	// ----------------------------------------------------------------------------------------------------		
	reeltm_core::t_mime_type table::get_record_mimetype(long recno)
	{
		reeltm_simple::list::t_list *p_rec;

		// get a pointer to the record
		p_rec = (reeltm_simple::list::t_list *)findrec(recno);

		// now get it
		return p_rec->mime_type;
	};
	// ----------------------------------------------------------------------------------------------------
	long table::get_record_number(long recno)
	{
		reeltm_simple::list::t_list *p_rec;

		// get a pointer to the record
		p_rec = (reeltm_simple::list::t_list *)findrec(recno);

		// now get it
		return p_rec->number;
	};
	// ----------------------------------------------------------------------------------------------------
	bool table::init_ok()
	{
		if (c_init_ok == FD_INIT_OK)
			return true;
		else
			return false;
	};
	// ----------------------------------------------------------------------------------------------------
	
}
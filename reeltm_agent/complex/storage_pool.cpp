//
// Created by rob on 27/12/17.
//

#include "storage_pool.h"

namespace reeltm_complex {

	// ----------------------------------------------------------------------------------------------------
	storage_pool::storage_pool()
	{
		co_list =				new reeltm_simple::list();
		co_list_size_hash =		new reeltm_simple::list();
		co_shmem =				new reeltm_core::shared_memory();
		co_shmem_size_hash =	new reeltm_core::shared_memory();
		co_storage =			new reeltm_simple::storage();

		c_init_ok = FD_INIT_NOT_OK;
	};
	// ----------------------------------------------------------------------------------------------------
	storage_pool::~storage_pool()
	{
		delete co_storage;
		delete co_shmem;
		delete co_list;
		delete co_list_size_hash;
		delete co_shmem_size_hash;
	};
	// ----------------------------------------------------------------------------------------------------	
	bool storage_pool::init_ok()
	{
		if (c_init_ok == FD_INIT_OK)
			return true;
		else
			return false;
	};
	// ----------------------------------------------------------------------------------------------------	

	void storage_pool::create_storage_pool(reeltm_core::t_name name, long size, long max_records, long freelist, reeltm_simple::t_pool_type POOL_TYPE, reeltm_simple::t_pool_type LIST_TYPE)
	{
		int r1 = 0;
		long hash_mem_required;
		long list_mem_required;
		long list_recsize;
		long hash_recsize;
		//long freelist;
		//long freelist_count;
		int returnval = 0;
		long count;
		void *p_rec_hash;
		//reeltm_core::t_name_struct parsed_name;
		long total_memory_required;
		long remaining_memory;
		long memory_to_deduct;

		// save the params
		strcpy(c_name, name);
		c_size = size;
		c_max_records = max_records;
		c_POOL_TYPE = POOL_TYPE;
		c_LIST_TYPE = LIST_TYPE;

		reeltm_core::misc *o_misc = new reeltm_core::misc();

		////////////////////////////////////////////////////////
		// calculate the size of the shared memory required
		////////////////////////////////////////////////////////

		// get the size of a storage pool list record
		list_recsize = sizeof(t_list_storage_pool);

		// get the amount of memory required for the list
		list_mem_required = co_list->calc_memory_required(list_recsize, max_records, freelist);

		// now get the memory for the hash list
		hash_recsize = sizeof(t_list_size_hash);
		c_max_size_hash_records = FD_COMPLEX_MAX_HASH_RECORDS;

		// get the amount of memory required for the list
		hash_mem_required = co_list_size_hash->calc_memory_required(hash_recsize, c_max_size_hash_records, c_max_size_hash_records);

		// now get the total amount of memory required
		total_memory_required = size;

		// now get the remaining memory for the storge pool
		memory_to_deduct = list_mem_required + hash_mem_required;

		remaining_memory = size - memory_to_deduct;

		// make sure there is enough memory
		if (remaining_memory <= 0)
		{
			// check to see if we have enough memory remaining
			reeltm_core::misc::log_error("STORAGE_POOL:CREATE_STORAGE_POOL", remaining_memory, FD_SIMPLE_LIST_NOT_ENOUGH_MEMORY_ALLOCATED, true);
		}

		////////////////////////////////////////////////////////////////////
		// attached the shared memory
		////////////////////////////////////////////////////////////////////

		// first we check if the storage pool has already been created
		// we do this by attempting to attach to the shmem required for the list
		r1 = co_shmem->attach_shared_memory(name, total_memory_required, true, true);

		if (r1 == 0 || r1 == FD_CORE_SHMEM_EXISTS)
		{
			// ignore a good or it exists
		}
		else
		{
			reeltm_core::misc::log_error("COMPLEX_STORAGE_POOL:CREATE_STORAGE_POOL", r1, FD_CORE_SHMEM_OPEN_ERROR, true);
		};

		// first work out where they all start
		cp_list_start = co_shmem->get_data_start();
		cp_hash_start = (char *)cp_list_start + list_mem_required ;
		cp_pool_start = (char *)cp_hash_start + hash_mem_required ;

		o_misc->show_test("CREATING STORAGE POOL, (list_mem_required)", list_mem_required, "bytes");
		o_misc->show_test("CREATING STORAGE POOL, (hash_mem_required)", hash_mem_required, "bytes");
		o_misc->show_test("CREATING STORAGE POOL, (remaining_memory)", remaining_memory, "bytes");

		// the shared memory was newly created
		// attach the list and int it

		o_misc->show_test("CREATING STORAGE POOL, (SIZE)", size, "bytes");
		o_misc->show_test("CREATING STORAGE POOL, (RECS)", max_records, "records");

		returnval = co_list->create_list(cp_list_start, list_recsize, max_records, freelist);
		returnval = co_list_size_hash->create_list(cp_hash_start, hash_recsize,  c_max_size_hash_records, c_max_size_hash_records);

		co_storage->create_storage(cp_pool_start, remaining_memory);

		// now add all of the records to the hash list
		for (count = 1; count <= FD_COMPLEX_MAX_HASH_RECORDS; count++)
		{
			p_rec_hash = co_list_size_hash->addrec();
			co_list_size_hash->commit_rec(p_rec_hash, FD_COMPLEX_LIST_RECORD);

		};

		c_init_ok = FD_INIT_OK;

		delete o_misc;

	};
	// ----------------------------------------------------------------------------------------------------
	void storage_pool::attach_storage_pool(const reeltm_core::t_name name, const reeltm_simple::t_pool_type POOL_TYPE, const reeltm_simple::t_pool_type LIST_TYPE)
	{
		std::stringstream ss_buf;
		void *p_shmem;

		long size;
		//reeltm_core::t_name_struct parsed_name;
		long list_size;
		long hash_size;
		long pool_size;

		////////////////////////////////////////////
		// attach the list
		////////////////////////////////////////////


		// first get the name
		ss_buf << name;

		p_shmem = co_shmem->attach_shared_memory((char *)ss_buf.str().c_str(), true);

		// check the return
		if (p_shmem <= 0)
		{
			std::cout << "*** Storage pool name -> " << ss_buf.str() << ", error was: " << p_shmem << "\n";
			reeltm_core::misc::log_error("STORAGE_POOL:ATTACH_STORAGE_POOL", FD_COMPLEX_POOL_DOES_NOT_EXIST, true);
		}


		// now get the start locations of the lists etc
		cp_list_start = p_shmem;
		co_list->attach_list(p_shmem);

		// get the list size
		list_size = co_list->get_list_size();

		// now attach the hash list
		cp_hash_start = (char *)p_shmem + list_size;
		co_list_size_hash->attach_list(cp_hash_start);

		// now get the hash size
		hash_size = co_list_size_hash->get_list_size();

		// now get the pool start and size
		cp_pool_start = (char *)cp_hash_start + hash_size;
		pool_size = ((reeltm_simple::storage::t_storage_header *) cp_pool_start)->size;

		// now attach the pool
		co_storage->attach_storage(cp_pool_start, pool_size);

		////////////////////////////////////////////
		// save the params
		strcpy(c_name, name);
		c_size = size;
		c_max_records = co_list->get_max_records();
		c_POOL_TYPE = POOL_TYPE;
		c_LIST_TYPE = LIST_TYPE;

		c_init_ok = FD_INIT_OK;
	};
	// ----------------------------------------------------------------------------------------------------		
	void storage_pool::detach_storage_pool()
	{

		// detach the memory for the storage
		co_storage->detach_storage();

		// detach the shmem for the list
		co_shmem->detach_shared_memory();

		// the pool is now invalid
		c_init_ok = FD_INIT_NOT_OK;

	};
	// ----------------------------------------------------------------------------------------------------		
	void storage_pool::destroy_storage_pool()
	{

		// destroy the memory for the storage
		co_storage->destroy_storage();

		// destroy the shmem for the list
		co_shmem->destroy_shared_memory();

		// the pool is now invalid
		c_init_ok = FD_INIT_NOT_OK;

	};
	// ----------------------------------------------------------------------------------------------------	
	void storage_pool::cleanup_storage_pool(const reeltm_core::t_name name, reeltm_simple::t_pool_type POOL_TYPE)
	{

		// now clean up the shmem
		co_shmem->cleanup_shared_memory(name);

	};
	// ----------------------------------------------------------------------------------------------------	
	long storage_pool::allocate_section(void *p_data, long size)
	{
		void *p_rec;
		long pool_recno;
		void *p_temp_pool_rec;
		long recno;
		long bucket_id;

		//std::cout << "DEBUG: In allocate section\n";

		// get the bucket id
		bucket_id = get_bucket_id(size);

		//std::cout << "DEBUG: In allocate section, bucket_id:" << bucket_id << "\n";

		// get a record number
		recno = pop_hash_bucket(bucket_id);

		//std::cout << "DEBUG: In allocate section, recno:" << recno << "\n";

		// if no recno was found from the hash then create a new one
		if (recno == 0)
		{

			// we just get a new record from the list and allocate the space from the pool
			p_rec = co_list->addrec();

			// get the recno
			recno = co_list->findrec(p_rec);

			if (p_rec == NULL) {
				reeltm_core::misc::log_error("STORAGE_POOL:ALLOCATE_SECTION", FD_COMPLEX_UNABLE_TO_ALLOCATE_LIST, true);
			};

			//std::cout << "DEBUG: In allocate section, getting space:" << size << "\n";

			// now get the space from the pool
			pool_recno = co_storage->get_storage_section(size);

			if (pool_recno == 0) {
				reeltm_core::misc::log_error("STORAGE_POOL:ALLOCATE_SECTION", FD_COMPLEX_UNABLE_TO_ALLOCATE_POOL, true);
			};

			// convert this to a pointer
			p_temp_pool_rec = co_storage->findrec(pool_recno);

			// only copy the data if p_data is not NULL
			if (p_data != NULL)
			{
				// now copy the data into the pool
				memcpy(p_temp_pool_rec, p_data, size);
			};

			// we now have a record so set the details on it

			// set the record pointer to it
			((t_list_storage_pool *)p_rec)->pool_recno = pool_recno;

			// set the size of the record
			((t_list_storage_pool *)p_rec)->simple_number_list.number = size;

			// now set the size of the data
			((t_list_storage_pool *)p_rec)->data_size = size;

		}
		else {

			// get a pointer to the record
			p_rec = findrec(recno);

			// get a pointer to the data
			p_temp_pool_rec = findrec_data(recno);

			// only copy the data if p_data is not NULL
			if (p_data != NULL)
			{
				// now copy the data into the pool
				memcpy(p_temp_pool_rec, p_data, size);
			};

			// and set the data size
			((t_list_storage_pool *)p_rec)->data_size = size;

		};

		// now commit it
		co_list->commit_rec(p_rec, FD_COMPLEX_LIST_RECORD);

		// now return the index to the pool section
		return recno;

	};
	// ----------------------------------------------------------------------------------------------------	
	long storage_pool::internal_allocate_section(long size, long pool_recno)
	{

		void *p_new_rec;
		long recno;

		// get a new record from the list
		p_new_rec = co_list->addrec();

		// set the record pointer to it
		((t_list_storage_pool *)p_new_rec)->pool_recno = pool_recno;

		// set the size of the record
		((t_list_storage_pool *)p_new_rec)->simple_number_list.number = size;

		// set the size of the record
		((t_list_storage_pool *)p_new_rec)->data_size = size;

		// now commit it
		co_list->commit_rec(p_new_rec, LIST_DEALLOCATED);

		// now get the new recno
		recno = co_list->findrec(p_new_rec);

		// now return the recno we passed in
		return recno;
	};
	// ----------------------------------------------------------------------------------------------------	
	void storage_pool::deallocate_section(long recno)
	{
		void *p_rec;
		long bucket_id;
		long record_size;
		void *p_data_rec;

		// get the pointer to the record
		p_rec = findrec(recno);

		if (p_rec == NULL) return;

		//std::cout << "locking record in deallocate_section " << recno << "\n";

		// lock the record
		co_list->lock(p_rec, true, false);

		// now set the flag to de-allocated
		co_list->commit_rec(p_rec, LIST_DEALLOCATED);

		// get the record size
		record_size = ((t_list_storage_pool *) p_rec)->simple_number_list.number;

		// get a ptr to the data
		p_data_rec = findrec_data(recno);

		// now 0 out the data
		memset(p_data_rec, 0, record_size);

		// get the hash bucket id
		bucket_id = get_bucket_id(record_size);

		// now push it onto the hash list
		push_hash_bucket(recno, bucket_id);

	};

	// ----------------------------------------------------------------------------------------------------	
	// push the hash bucket entry
	void storage_pool::push_hash_bucket(long recno, long bucket_id)
	{
		long previous_hash_recno;
		void *p_hash_rec;
		void *p_rec;

		// get the pointer to this record
		p_hash_rec = co_list_size_hash->findrec(bucket_id);

		//std::cout << "locking record in push_hash_bucket " << recno << "\n";

		// lock the record
		co_list_size_hash->lock(p_hash_rec, true, false);

		//  set the new one
		p_rec = co_list->findrec(recno);

		// check if the linked list trans is open
		if (((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback1 == 1)
		{
			// rollback the linked list
			((t_list_size_hash *) p_hash_rec)->simple_number_list.number = ((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback2;
			((t_list_storage_pool *) p_rec)->hash_linked_list = ((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback3;

			// set the linked list trans closed
			((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback1 = 0;
		}

		// get the existing head recno
		previous_hash_recno = ((t_list_size_hash *) p_hash_rec)->simple_number_list.number;

		// save the information for rollback
		((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback2 = previous_hash_recno;
		((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback3 = ((t_list_storage_pool *) p_rec)->hash_linked_list;

		// set the linked list trans open
		((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback1 = 1;

		// and set it to the new location
		((t_list_size_hash *) p_hash_rec)->simple_number_list.number = recno;

		// set the new recno to the old previous_hash_no
		((t_list_storage_pool *) p_rec)->hash_linked_list = previous_hash_recno;

		// now close the linked list tran
		((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback1 = 0;

		// now commit it
		co_list_size_hash->commit_rec(p_hash_rec, FD_COMPLEX_LIST_RECORD);

	};

	// ----------------------------------------------------------------------------------------------------		
	// pop the hash bucket
	long storage_pool::pop_hash_bucket(long bucket_id)
	{
		void *p_hash_rec;
		long recno;
		void *p_rec;
		long next_recno;

		// get the pointer to this hash record
		p_hash_rec = co_list_size_hash->findrec(bucket_id);

		// now get the recno of the first in the list
		recno = ((t_list_size_hash *) p_hash_rec)->simple_number_list.number;

		// if the recno is == 0 then return this, as this hash bucket is empty
		if (recno == 0) return 0;

		//std::cout << "locking record in pop_hash_bucket " << recno << "\n";

		// lock the record
		co_list_size_hash->lock(p_hash_rec, true, false);

		// now get the p_rec of this recno
		p_rec = co_list->findrec(recno);

		// check if the linked list trans is open
		if (((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback1 == 1)
		{
			// rollback the linked list
			((t_list_size_hash *) p_hash_rec)->simple_number_list.number = ((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback2;
			((t_list_storage_pool *) p_rec)->hash_linked_list = ((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback3;

			// set the linked list trans closed
			((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback1 = 0;
		}

		// now get the next recno
		next_recno = ((t_list_storage_pool *) p_rec)->hash_linked_list;

		// save the info for rollback
		((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback2 = ((t_list_size_hash *) p_hash_rec)->simple_number_list.number;
		((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback3 = ((t_list_storage_pool *) p_rec)->hash_linked_list;
		((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback1 = 1;

		// now save this to the hash list
		((t_list_size_hash *) p_hash_rec)->simple_number_list.number = next_recno;

		// and zero out the linked list entry
		((t_list_storage_pool *) p_rec)->hash_linked_list = 0;

		// close the linked list transaction
		((reeltm_simple::list::t_list_header *) cp_hash_start)->rollback1 = 0;

		// now commit it
		co_list_size_hash->commit_rec(p_hash_rec, FD_COMPLEX_LIST_RECORD);

		// now return the recno of the popped record
		return recno;
	};
	// ----------------------------------------------------------------------------------------------------
	//
	// modify FD_COMPLEX_MAX_HASH_RECORDS if this procedure is changed
	//
	long storage_pool::get_bucket_id(long value)
	{
		long bucket_id;
		reeltm_core::misc *o_misc = new reeltm_core::misc();

		// check if in the first band 0 - 1024 bytes (10 byte blocks)
		// 1024 = 103 buckets
		if (value <= 1024)
		{
			// it is less or equal to 8k to increment in 10 byte blocks
			bucket_id = o_misc->calculate_hash_bucket(value, 103, 1, 10, 1);

			delete o_misc;

			// now return it and exit
			return bucket_id;
		};


		// check if in the first band 1,025 - 8,192 bytes (100 byte blocks)
		// 7168 = 72 buckets
		if (value > 1024 && value <= 8192)
		{
			// it is less or equal to 8k to increment in 100 byte blocks
			bucket_id = o_misc->calculate_hash_bucket(value, 72, 104, 100, 1024);

			delete o_misc;

			// now return it and exit
			return bucket_id;
		};

		// check if the value is in the second band 8,193 - 65,536 (1000 byte blocks)
		// 57344 = 58 buckets
		if (value > 8192 && value <= 65536)
		{
			// it is incremented in 1000 byte blocks
			bucket_id = o_misc->calculate_hash_bucket(value, 58, (104 + 72), 1000, 8192);

			delete o_misc;

			// now return it and exit
			return bucket_id;
		};
		// check if the value is in the second band 65,537 - 1,024,000 (10,000 byte blocks)
		// 958463 = 96 buckets
		if (value > 65537 && value <= 1024000)
		{
			// it is incremented in 10000 byte blocks
			bucket_id = o_misc->calculate_hash_bucket(value, 96, (104 + 72 + 58), 10000, 65537);

			delete o_misc;

			// now return it and exit
			return bucket_id;
		};

		// check if the value is in the second band 1,024,000 - 10,240,000 (100,000 byte blocks)
		// 9215999 = 93 buckets
		if (value > 1024001 && value <= 10240000)
		{
			// it is incremented in 10000 byte blocks
			bucket_id = o_misc->calculate_hash_bucket(value, 93, (104 + 72 + 58 + 96), 100000, 1024001);

			delete o_misc;

			// now return it and exit
			return bucket_id;
		};

		// check if the value is in the second band 10,240,001 - 102,400,000 (1,000,000 byte blocks)
		// 92159999 = 93 buckets
		if (value > 10240001 && value <= 102400000)
		{
			// it is incremented in 10000 byte blocks
			bucket_id = o_misc->calculate_hash_bucket(value, 93, (104 + 72 + 58 + 96 + 93), 1000000, 10240001);

			delete o_misc;

			// now return it and exit
			return bucket_id;
		};

		// check if the value is in the second band 102,400,001 - 1,024,000,000 (10,000,000 byte blocks)
		// 921599999 = 93 buckets
		//if (value > 102400001 && value <= 1024000000)
		if (value > 102400001)
		{
			// it is incremented in 10000 byte blocks
			bucket_id = o_misc->calculate_hash_bucket(value, 93, (104 + 72 + 58 + 96 + 93 + 93), 10000000, 102400001);

			//std::cout << "DEBUG:in get_bucket_id:" << bucket_id << "\n";

			delete o_misc;

			// now return it and exit
			return bucket_id;
		};

		// we shouldn't ever return 0, but here we are
		return 0;
	};
	// ----------------------------------------------------------------------------------------------------
	long storage_pool::write_data(long recno, void *p_data, long size)
	{
		void *p_data_rec;
		void *p_rec;
		storage_pool::t_data_size rec_size;
		long new_recno;
		//long remaining_size;
		//long pool_recno;
		//long new_pool_recno;
		//void *p_new_rec;

		// first get a pointer to the start of the data
		p_data_rec = findrec_data(recno);

		if (p_data_rec == NULL) {
			reeltm_core::misc::log_error("STORAGE_POOL:WRITE_DATA", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);
		};

		// get a pointer to the record
		p_rec = findrec(recno);

		if (p_rec == NULL) {
			reeltm_core::misc::log_error("STORAGE_POOL:WRITE_DATA", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);
		};

		// get the size of the data section
		rec_size = get_data_size(recno);

		// is the size of the data bigger
		if (size > rec_size.section_size) {

			// the size is bigger so we need to delete this record and move it
			deallocate_section(recno);

			// now allocate a new one
			new_recno = allocate_section(p_data, size);

			// return new_recno
			return new_recno;

		}

			// size is smaller so there is some left over
		else if (size < rec_size.section_size) {

			// the size is bigger so we need to delete this record and move it
			deallocate_section(recno);

			// now allocate a new one
			new_recno = allocate_section(p_data, size);

			// return new_recno
			return new_recno;
		}

			// the sizes are the same
		else {

			//std::cout << "locking record in write_data " << recno << "\n";

			// lock it
			co_list->lock(p_rec, true, false);

			// copy in the new data into the old spot
			memcpy(p_data_rec, p_data, size);

			// now commit it
			co_list->commit_rec(p_rec, FD_COMPLEX_LIST_RECORD);

			// return recno
			return recno;

		};

	};
	// ----------------------------------------------------------------------------------------------------	
	void *storage_pool::findrec_data(long recno)
	{
		void *p_retval;
		long pool_recno;
		void *p_rec;

		// find the list record
		p_rec = co_list->findrec(recno);

		if (p_rec == NULL) return NULL;

		// now get the pointer to the storage location
		pool_recno = ((t_list_storage_pool *) p_rec)->pool_recno;

		// now get a pointer to the start of the pool record
		p_retval = co_storage->findrec(pool_recno);

		return p_retval;
	};

	// ----------------------------------------------------------------------------------------------------	
	void *storage_pool::findrec(long recno)
	{

		void *p_rec;

		// find the list record
		p_rec = co_list->findrec(recno);

		if (p_rec == NULL) return NULL;

		return p_rec;
	};
	// ----------------------------------------------------------------------------------------------------	
	long storage_pool::get_hwm()
	{
		long hwm;

		hwm = co_storage->get_current_high_water_mark_offset();

		return hwm;
	};
	// ----------------------------------------------------------------------------------------------------	
	long storage_pool::get_used_space()
	{
		long used_space;

		used_space = co_storage->get_used_space();

		return used_space;
	};
	// ----------------------------------------------------------------------------------------------------			
	long storage_pool::get_total_space()
	{
		long total_space;

		total_space = co_storage->get_total_space();

		return total_space;
	};
	// ----------------------------------------------------------------------------------------------------	
	long storage_pool::get_used_records()
	{
		long used_records;

		used_records = co_list->c_high_water_mark();

		return used_records;
	};
	// ----------------------------------------------------------------------------------------------------	
	long storage_pool::get_free_records()
	{
		long free_records;

		free_records = co_list->get_free_records();

		return free_records;
	};
	// ----------------------------------------------------------------------------------------------------	
	long storage_pool::get_total_records()
	{
		long total_records;

		total_records = co_list->get_max_records();

		return total_records;
	};
	// ----------------------------------------------------------------------------------------------------	
	long storage_pool::get_freelist_records()
	{
		long freelist_records;

		freelist_records = co_list->get_freelist_records();

		return freelist_records;
	};

	// ----------------------------------------------------------------------------------------------------	
	void storage_pool::get_name(reeltm_core::t_name &name)
	{
		strncpy(name, c_name, sizeof(reeltm_core::t_name));
	};
	// ----------------------------------------------------------------------------------------------------	
	storage_pool::t_data_size storage_pool::get_data_size(long recno)
	{
		long section_size;
		long data_size;
		void *p_rec;
		storage_pool::t_data_size size;

		// find the list record
		p_rec = co_list->findrec(recno);

		if (p_rec == NULL) {
			reeltm_core::misc::log_error("STORAGE_POOL:GET_DATA_SIZE", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);
		};

		// now get the storage location size
		data_size = ((t_list_storage_pool *) p_rec)->data_size;
		section_size = ((t_list_storage_pool *) p_rec)->simple_number_list.number;

		size.data_size = data_size;
		size.section_size = section_size;

		return size;
	};
	// ----------------------------------------------------------------------------------------------------
	void storage_pool::get_data(long recno, void *buf, long size)
	{
		void *p_rec_data;

		// get the p_rec_data
		p_rec_data = findrec_data(recno);

		if (p_rec_data == NULL) {
			reeltm_core::misc::log_error("STORAGE_POOL:GET_DATA", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);
		};

		// copy the data into the buffer
		memcpy(buf, p_rec_data, size);
	};
	// ----------------------------------------------------------------------------------------------------

	void *storage_pool::get_data(long recno)
	{
		void *p_rec_data;

		// get the p_rec_data
		p_rec_data = findrec_data(recno);

		if (p_rec_data == NULL) {
			reeltm_core::misc::log_error("STORAGE_POOL:GET_DATA", FD_COMPLEX_UNABLE_TO_FIND_RECORD, true);
		};

		return p_rec_data;
	};

	// ----------------------------------------------------------------------------------------------------
	
}
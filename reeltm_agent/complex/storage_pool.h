//
// Created by rob on 27/12/17.
//

#ifndef REELTM_AGENT_STORAGE_POOL_H
#define REELTM_AGENT_STORAGE_POOL_H

#include "complex.h"

namespace reeltm_complex {
	
	class storage_pool {

	public:

		// type complex pool
		struct t_list_storage_pool {
			reeltm_simple::list::t_list							simple_number_list; //<- the size of the space is stored in this list as the 'number'
			long											data_size; // <- size of the data
			long											pool_recno;	// <- offset to start
			long											hash_linked_list; // next recno in the deallocated hash linked list (if deallocated)
		};

		// type size hash
		struct t_list_size_hash {
			reeltm_simple::list::t_list					simple_number_list; //<- the hash pointer is stored in this list as the 'number', this is because the deleted list doesn't need it
		};

		// size of the data and the section it is in
		struct t_data_size {
			long	data_size;
			long	section_size;
		};

		// constructor
		storage_pool();

		// destructor
		~storage_pool();

		// create the complex storage pool
		void create_storage_pool(reeltm_core::t_name name, long size, long max_records, long freelist, reeltm_simple::t_pool_type POOL_TYPE, reeltm_simple::t_pool_type LIST_TYPE);

		// attach a storage
		void attach_storage_pool(const reeltm_core::t_name name, const reeltm_simple::t_pool_type POOL_TYPE, const reeltm_simple::t_pool_type LIST_TYPE);

		// detach the shared memory
		void detach_storage_pool();

		// destroy the shared memory segment permanently
		void destroy_storage_pool();

		// cleanup the storage pool
		void cleanup_storage_pool(const reeltm_core::t_name name, reeltm_simple::t_pool_type POOL_TYPE);

		// allocate a section and return the offset to it
		// p_data is the pointer to the start of some data
		// returns a long that is the recno
		long allocate_section(void *p_data, long size);

		// deallocate a storage pool section by its record number
		void deallocate_section(long recno);

		// get data, pass in the recno, size and a buffer
		void get_data(long recno, void *buf, long size);

		// get data pointer
		void *get_data(long recno);

		// get the size of the data
		t_data_size get_data_size(long recno);

		// write data
		// recno is the offset (the record nummber)
		// p_data is the start of the data
		// size is the size of p_data
		long write_data(long recno, void *p_data, long size);

		// get the hwm
		long get_hwm();

		long get_used_space();

		long get_total_space();

		long get_free_records();

		long get_total_records();

		long get_used_records();

		long get_freelist_records();

		void get_name(reeltm_core::t_name &name);

		// init ok
		bool init_ok();

		// location of the start address of the storage pool
		void *cp_pool_start;

		// size of the pool
		long c_size;

		// define the simple storage pool
		// this manages its own shared memory
		reeltm_simple::storage	*co_storage;

		// define the simple list for our inode management
		reeltm_simple::list		*co_list;

		// the simple list does not manage its own shared memory, so create a shmem object
		reeltm_core::shared_memory	*co_shmem;

	private:
		// init_ok function
		long c_init_ok;

		// location of the start address of the list
		void *cp_list_start;

		// location of the start address of the hash
		void *cp_hash_start;

		// convert an offset into a pointer to get the start of the data
		void *findrec_data(long recno);



		// the simple list for the size hash buckets
		reeltm_simple::list *co_list_size_hash;

		// the simple list does not manage its own shared memory, so create a shmem object
		reeltm_core::shared_memory	*co_shmem_size_hash;

		// get the bucket id based on the value passed in
		long get_bucket_id(long value);

		// push the hash bucket entry
		void push_hash_bucket(long recno, long bucket_id);

		// pop the hash bucket
		long pop_hash_bucket(long bucket_id);

		// get a pointer to the list record
		void *findrec(long recno);

		// internally allocate a storage section if we already know its offset
		// internal to storage engine
		long internal_allocate_section(long size, long pool_recno);

		// name for both the pool and the list shmem
		reeltm_core::t_name c_name;

		// number of records in the list
		long c_max_records;

		// number of records in the size hash list
		long c_max_size_hash_records;

		// the pool type
		reeltm_simple::t_pool_type c_POOL_TYPE;

		// the pool type
		reeltm_simple::t_pool_type c_LIST_TYPE;

		
	};
}

#endif //REELTM_AGENT_STORAGE_POOL_H

//
// Created by rob on 27/12/17.
//

#include "testcase.h"

namespace reeltm_test {

	// ----------------------------------------------------------------------------------------------------
	testcase::testcase() {

	};
	// ----------------------------------------------------------------------------------------------------
	testcase::~testcase() {

	}
	// -----------------------------------------------------------------------------------------------------------------
	int testcase::test_locks(std::vector<std::string>& tokens, reeltm_core::misc *co_misc) {

		// test locks

		int r1;
		int r2;
		int r3;
		reeltm_core::lock::t_mutex my_mutex;
		reeltm_core::lock *o_lock = new reeltm_core::lock();

		r1 = o_lock->attach(&my_mutex, true);
		r2 = o_lock->setlock(true);
		r3 = o_lock->unlock();


		co_misc->show_test("LOCAL LOCK ATTACH", r1);
		co_misc->show_test("LOCAL LOCK SETLOCK", r2);
		co_misc->show_test("LOCAL LOCK UNLOCK", r3);

		delete o_lock;

		return 0;

	};
	// -----------------------------------------------------------------------------------------------------------------
	int testcase::test_sharedlocks(std::vector<std::string>& tokens, reeltm_core::misc *co_misc) {
		// test sharedlocks <name>

		int r1;
		int r2;
		int r3;
		int r4;
		char c_name[1000];

		reeltm_core::lock::t_mutex my_mutex;
		reeltm_core::lock *o_lock = new reeltm_core::lock();
		reeltm_core::shared_memory *o_shmem = new reeltm_core::shared_memory();


		// check params
		if (tokens.size() < 3)
		{
			co_misc->show_usage(tokens, "test sharedlocks <name>");
			return -1;
		}

		// copy in the params
		strcpy(c_name, tokens.at(2).c_str());

		// attach it
		o_shmem->cleanup_shared_memory(c_name);
		o_shmem->attach_shared_memory(c_name, sizeof(my_mutex), true, true);

		r1 = o_lock->attach(&my_mutex, true);
		r2 = o_lock->setlock(true);
		r3 = o_lock->unlock();

		// destroy the shmem
		r4 = o_shmem->destroy_shared_memory();

		co_misc->show_test( "SHMEM LOCK ATTACH", r1);
		co_misc->show_test("SHMEM LOCK SETLOCK", r2);
		co_misc->show_test("SHMEM LOCK UNLOCK", r3);
		co_misc->show_test("SHMEM LOCK DESTROY", r4);

		delete o_lock;
		delete o_shmem;


		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
	int testcase::test_sharedmemory(std::vector<std::string>& tokens, reeltm_core::misc *co_misc) {

		// test sharedmemory <name> <teststring>

		// check params
		if (tokens.size() < 4)
		{
			co_misc->show_usage(tokens, "test sharedmemory <name> <teststring>");
			return -1;
		}

		char c_name[1000];
		char c_teststring[1000];
		void *p_start;

		strcpy(c_name, tokens.at(2).c_str());
		strcpy(c_teststring, tokens.at(3).c_str());


		// test core shmem
		reeltm_core::shared_memory *o_shmem = new reeltm_core::shared_memory();

		// attach it
		//o_shmem->cleanup_shared_memory(c_name);
		o_shmem->attach_shared_memory(c_name, sizeof(c_teststring), true, true);

		// show the shmem size
		co_misc->show_test("SHARED MEMORY SIZE", o_shmem->get_data_size(), "bytes");

		//set a pointer to the start location
		p_start = o_shmem->get_data_start();

		// copy in some test data
		strcpy((char *)p_start, c_teststring);

		// detach it and re-attach it again
		o_shmem->detach_shared_memory();
		o_shmem->attach_shared_memory(c_name, sizeof(c_teststring), false, true);

		co_misc->show_test("SHARED MEMORY TEST", (char *) p_start, c_teststring);

		// now cleanup
		o_shmem->destroy_shared_memory();

		// now detach it
		o_shmem->detach_shared_memory();

		delete o_shmem;

		return 0;

	};
	// -----------------------------------------------------------------------------------------------------------------
	int testcase::test_list(std::vector<std::string>& tokens, reeltm_core::misc *co_misc) {

		// test list <name>
		if (tokens.size() < 3)
		{
			co_misc->show_usage(tokens, " test list <name> <size>");
			return -1;
		};

		// set up the params
		char c_name[1000];
		//long maxrecs = 1000000;
		long maxrecs;
		strcpy(c_name, tokens.at(2).c_str());
		//std::stringstream ss_maxrecs(tokens.at(3)); long maxrecs; ss_maxrecs >> maxrecs;
		maxrecs = atoi(tokens.at(3).c_str());
		std::stringstream ss_buf;

		// test simple list
		reeltm_simple::list *o_list = new reeltm_simple::list;
		reeltm_core::misc *o_misc = new reeltm_core::misc;
		reeltm_core::shared_memory *o_shmem = new reeltm_core::shared_memory();


		// create a new structure which encapsulates the original list type
		struct t_my_rec {
			reeltm_simple::list::t_list		simple_list;
			char						data[18];    // this is the size of the varible key
		};

		t_my_rec my_rec;
		t_my_rec *p_my_rec;
		p_my_rec = &my_rec;


		long recsize = sizeof(t_my_rec);
		long freelist = 0;
		int returnval;
		int r1;
		std::string my_msgout;

		// get the amount of memory required for the list
		long mem_required;

		mem_required = o_list->calc_memory_required(recsize,maxrecs,freelist);

		//co_misc->show_msgout();
		co_misc->show_test("TOTAL LIST SIZE", mem_required, "bytes");


		// create a shared memory area of ten records of the above type

		//o_shmem->cleanup_shared_memory(c_name);
		r1 = o_shmem->attach_shared_memory(c_name, mem_required, true, true);

		co_misc->show_test("STARTING AT", (long)o_shmem->get_data_start(), "ptr");

		// did we attach it for the first time
		if (r1 == FD_CORE_SHMEM_EXISTS)
		{
			// attach the list but do not initilise it
			o_list->attach_list(o_shmem->get_data_start());
			co_misc->show_test("ATTACHING", maxrecs, "records");
			co_misc->show_test("OF SIZE", recsize, "bytes");
			//std::cout << "ATTACHING " << maxrecs << "RECORDS OF " << recsize << " BYTES IN SIZE" << "\n";

		} else if (r1 == 0)
		{
			// the shared memory was newly created
			// attach the list and int it
			returnval = o_list->create_list(o_shmem->get_data_start(), recsize,maxrecs,freelist);

			co_misc->show_test("INITILISING", maxrecs, "records");
			co_misc->show_test("OF", recsize, "bytes");

			//std::cout << "INITILISING " << maxrecs << " RECORDS OF " << recsize << " BYTES IN SIZE" << " = " << returnval << "\n";

		} else
		{
			co_misc->show_error("FAILED TO CREATE LIST", tokens);
			return -1;
		};

//		long my_freelist_count;
//		my_freelist_count = o_list->get_freelist_record_count();

		//std::cout << "NUMBER OF FREELIST RECORDS = " << my_freelist_count << "\n";
		//std::cout << "SIZE OF VARIABLE KEY = " << sizeof(p_my_rec->data) << " BYTES\n";

		co_misc->show_test("OF VARIABLE KEY SIZE", sizeof(p_my_rec->data), "bytes");

		// start the timer
		o_misc->timer_start();

		// add a heap of records
		int i;
		char ci[20];
		void *p_rec;

		for (i=1; i <= maxrecs; i++)
		{
			my_rec.simple_list.number = i;
			sprintf(ci, "%i", i);

			// add the record and get a pointer to it
			// we can typecast the pointer directly to my record type if we want
			// this makes it pretty convenient to use it
			p_my_rec = (t_my_rec *) o_list->addrec();

			// if the pointer reurned is null then the list is full
			if (p_my_rec == NULL) break;

			// this will return a pointer to a record with the mutex locked, and the
			// flag still at "P" pending.

			// now copy in the name and the count

			strncpy(p_my_rec->simple_list.name, "SOME NAME ", sizeof(p_my_rec->data));
			strncat(p_my_rec->simple_list.name, ci, sizeof(p_my_rec->data));

			p_my_rec->simple_list.number = i;

			// if we are finished updating it, now commit it
			// when we commit a recrd we optionally can change the flag
			o_list->commit_rec(p_my_rec, "R");
		};

		long tick;

		tick = o_misc->timer_stop();
		o_misc->timer_start();

		ss_buf.str("");
		ss_buf << "TIME TO ADD " << maxrecs << " RECORDS";
		co_misc->show_test(ss_buf.str().c_str(), tick, "ms");

		// find a record
		t_my_rec *p_my_rec2 = (t_my_rec *) o_list->findrec("R", 3);  // find a number entry
		t_my_rec *p_my_rec3 = (t_my_rec *) o_list->findrec(3); // find a recno

		co_misc->show_test("LOOKUP TEST", p_my_rec3->simple_list.name, "SOME NAME 3");

		//std::cout << "FOUND = " << p_my_rec3->simple_list.name << " = SOME NAME 999998\n";

		long my_rec2 = o_list->findrec(p_my_rec2);
		co_misc->show_test("FIND RECORD NUMBER BY P_REC", my_rec2, 3);
		//std::cout << "FIND RECORD NUMBER BY P_REC = " << my_rec2 << " = 999998\n";

		//now delete them all
		for (i=1; i <= maxrecs; i++)
		{
			// get the p_rec
			p_rec = o_list->findrec(i);

			// now delete it
			o_list->delrec(p_rec);
		}

		tick = o_misc->timer_stop();
		o_misc->timer_start();

		ss_buf.str("");
		ss_buf << maxrecs << " RECORDS DELETED IN";
		co_misc->show_test(ss_buf.str().c_str(), tick, "ms");

		//std::cout << "Records deleted in " << tick << " milliseconds!" << "\n";


		// now add them again
		for (i=1; i <= maxrecs; i++)
		{
			my_rec.simple_list.number = i;
			sprintf(ci, "%i", i);

			// add the record and get a pointer to it
			// we can typecast the pointer directly to my record type if we want
			// this makes it pretty convenient to use it
			p_my_rec = (t_my_rec *) o_list->addrec();

			// if the pointer reurned is null then the list is full
			if (p_my_rec == NULL) break;

			// this will return a pointer to a record with the mutex locked, and the
			// flag still at "P" pending.

			// now copy in the name and the count

			strncpy(p_my_rec->simple_list.name, "SOME NAME ", sizeof(p_my_rec->data));
			strncat(p_my_rec->simple_list.name, ci, sizeof(p_my_rec->data));

			p_my_rec->simple_list.number = i;

			// if we are finished updating it, now commit it
			// when we commit a recrd we optionally can change the flag
			o_list->commit_rec(p_my_rec, "R");
		};

		tick = o_misc->timer_stop();

		ss_buf.str("");
		ss_buf << maxrecs << " RECORDS RE-ADDED IN";
		co_misc->show_test(ss_buf.str().c_str(), tick, "ms");
		//std::cout << "Records re-added added in " << tick << " milliseconds!" << "\n";


		my_rec2 = o_list->findrec(p_my_rec2);
		co_misc->show_test("FIND RECORD NUMBER BY P_REC", my_rec2, 3);
		//std::cout << "FIND RECORD NUMBER BY P_REC = " << my_rec2 << " = 999998\n";


		// lock it
		o_list->lock(p_my_rec2, true, false);

		// unlock it
		o_list->unlock(p_my_rec2);

		//co_misc->show_test("SIMPLE LIST ADD & FIND", p_my_rec2->simple_list.name, "SOME NAME 999998");
		//std::cout << "SIMPLE LIST ADD & FIND = " << p_my_rec2->simple_list.name << " = SOME NAME 3\n";

		delete o_list;
		delete o_misc;

		o_shmem->destroy_shared_memory();
		delete o_shmem;

		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
	int testcase::test_storage(std::vector<std::string>& tokens, reeltm_core::misc *co_misc)
	{

		// test storage <name> <size>
		if (tokens.size() < 4)
		{
			co_misc->show_usage(tokens, " test storage <name> <size>");
			return -1;
		};

		// set up the params
		char c_name[1000];
		long c_size;
		strcpy(c_name, tokens.at(2).c_str());
		c_size = atoi(tokens.at(3).c_str());

		long offset;
		void *p_storage;
		//long space = 10000;
		char charput[200] = "123456789";
		char charget[200];

		// create a storage object
		reeltm_simple::storage *o_storage = new reeltm_simple::storage;

		co_misc->show_test("ATTACHING STORAGE OF", c_size, "bytes");
		//std::cout << "ATTACHING " << space << " BYTES OF STORAGE SPACE\n";

		// attach some space
		o_storage->cleanup(c_name);
		o_storage->attach_storage(c_name, c_size);

		// allocate a piece of storage
		offset = o_storage->get_storage_section(strlen(charput));

		// convert this to a pointer
		p_storage = o_storage->findrec(offset);

		// put some data in it
		strncpy( (char *)p_storage, charput, strlen(charput) );

		// now get it back
		p_storage = NULL;
		p_storage = o_storage->findrec(offset);

		strncpy( charget, (char *)p_storage, sizeof(charput) );

		co_misc->show_test("STORAGE INPUT OUTPUT TEST", charput, charget);
		//std::cout << "STORAGE IN = " << charput << "\n";
		//std::cout << "STORAGE OUT = " << charget << "\n";

		co_misc->show_test("CURRENT USED SPACE", o_storage->get_used_space(), "bytes");
		co_misc->show_test("TOTAL SPACE", o_storage->get_total_space(), "bytes");

		//std::cout << "CURRENT USED SPACE = " << o_storage->get_used_space() << " BYTES\n";;
		//std::cout << "TOTAL SPACE = " << o_storage->get_total_space() << " BYTES\n";;

		// destroy the storage
		o_storage->destroy_storage();

		delete o_storage;

		// ------------------------------------------------------------------------------------------------
		// do the storage test again using supplied shmem instead of internal shmem

		// create a shared memory object
		reeltm_core::shared_memory *o_shmem = new reeltm_core::shared_memory;
		void *p_shmem_start;
		long shmem_size;

		// create a storage object
		o_storage = new reeltm_simple::storage;

		// clean it up if it already exists
		o_storage->cleanup(c_name);
		o_storage->attach_storage(c_name, c_size);

		// now allocate some space
		o_shmem->attach_shared_memory(c_name, c_size, true, true);

		// get the start of the shmem
		p_shmem_start = o_shmem->get_data_start();

		// get the size
		shmem_size =  o_shmem->get_data_size();

		// now attach it externally to the storage object
		o_storage->create_storage(p_shmem_start, shmem_size);

		co_misc->show_test("ATTACHING EXTERNAL STORAGE OF", c_size, "bytes");
		//std::cout << "ATTACHING " << space << " BYTES OF STORAGE SPACE\n";

		// allocate a piece of storage
		offset = o_storage->get_storage_section(strlen(charput));

		// convert this to a pointer
		p_storage = o_storage->findrec(offset);

		// put some data in it
		strncpy( (char *)p_storage, charput, strlen(charput) );

		// now get it back
		p_storage = NULL;
		p_storage = o_storage->findrec(offset);

		strncpy( charget, (char *)p_storage, sizeof(charput) );

		co_misc->show_test("STORAGE INPUT OUTPUT TEST", charput, charget);
		//std::cout << "STORAGE IN = " << charput << "\n";
		//std::cout << "STORAGE OUT = " << charget << "\n";

		co_misc->show_test("CURRENT USED SPACE", o_storage->get_used_space(), "bytes");
		co_misc->show_test("TOTAL SPACE", o_storage->get_total_space(), "bytes");

		//std::cout << "CURRENT USED SPACE = " << o_storage->get_used_space() << " BYTES\n";;
		//std::cout << "TOTAL SPACE = " << o_storage->get_total_space() << " BYTES\n";;

		// destroy the storage
		o_storage->destroy_storage();

		// destroy the shmem
		o_shmem->destroy_shared_memory();

		delete o_storage;
		delete o_shmem;

		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
	int testcase::test_storagepool(std::vector<std::string>& tokens, reeltm_core::misc *co_misc)
	{

		// test storagepool <name> <size> <max_records> <POOL_TYPE>
		if (tokens.size() < 6)
		{
			co_misc->show_usage(tokens, " test storagepool <name> <size> <max_records> <POOL_TYPE> <LIST_TYPE>");
			return -1;
		};

		// set up the params
		std::stringstream ss_name(tokens.at(2));
		std::stringstream ss_size(tokens.at(3));
		std::stringstream ss_max_records(tokens.at(4));
		std::stringstream ss_num_pool_type(tokens.at(5)); long l_num_pool_type; ss_num_pool_type >> l_num_pool_type;
		std::stringstream ss_num_list_type(tokens.at(6)); long l_num_list_type; ss_num_list_type >> l_num_list_type;


		// --------------------------------------

		reeltm_core::t_name name; ss_name >> name;
		long size; ss_size >> size;
		long max_records; ss_max_records >> max_records;
		long pool_rec;
		long new_pool_rec;
		long new_pool_rec2;
		char some_data[] = "<the quick brown fox />";
		char some_more_data[] = "<aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa/>";
		reeltm_complex::storage_pool::t_data_size some_data_size;
		char my_some_data[200];
		std::stringstream ss_buf;

		// create a storage object
		reeltm_complex::storage_pool *o_storage_pool = new reeltm_complex::storage_pool;

		//ss_buf << "  ATTACHING COMPLEX STORAGE POOL OF " << max_records << " RECORDS, " << size << " BYTES, TYPE " << POOL_TYPE << "\n";
		co_misc->show_test("ATTACHING COMPLEX STORAGE POOL OF", max_records, "records");
		co_misc->show_test("OF", size, "bytes");
		co_misc->show_test("OF", l_num_pool_type, "pool type");
		co_misc->show_test("OF", l_num_list_type, "list type");


		//co_misc->show_outmsg(ss_buf.str().c_str());

		// attach it
		o_storage_pool->cleanup_storage_pool(name, (reeltm_simple::t_pool_type)l_num_pool_type);
		o_storage_pool->create_storage_pool(name, size, max_records, max_records, (reeltm_simple::t_pool_type)l_num_pool_type, (reeltm_simple::t_pool_type)l_num_list_type);

		// now allocate a section
		pool_rec = o_storage_pool->allocate_section(&some_data, sizeof(some_data));

		// now get its size
		some_data_size = o_storage_pool->get_data_size(pool_rec);

		//std::cout << "RETRIEVING SECTION OF SIZE = " << some_data_size << "\n";
		co_misc->show_test("RETRIEVE SECTION SIZE TEST", some_data_size.data_size, sizeof(some_data));

		// now get the data
		o_storage_pool->get_data(pool_rec, my_some_data, some_data_size.data_size);

		// now display the data
		//std::cout << "RETRIEVING SECTION DATA = '" << my_some_data << "'\n";
		co_misc->show_test("RETRIEVE SECTION DATA TEST", my_some_data, some_data);

		// now change its data
		new_pool_rec = o_storage_pool->write_data(pool_rec, &some_more_data, sizeof(some_more_data));

		// now write the original data back again
		new_pool_rec2 = o_storage_pool->write_data(new_pool_rec, &some_data, sizeof(some_data));

		// ***************************
		// HACK
		// now write some data into the next one
		//o_storage_pool->write_data(3, some_more_data2, sizeof(some_more_data2));
		// ************************

		// now dellocate section
		o_storage_pool->deallocate_section(pool_rec);

		// now allocate a section again
		pool_rec = o_storage_pool->allocate_section(&some_data, sizeof(some_data));

		// now destroy it
		o_storage_pool->destroy_storage_pool();

		delete o_storage_pool;

		return 0;


	};

	// ----------------------------------------------------------------------------------------------------
	int testcase::test_table(std::vector<std::string>& tokens, reeltm_core::misc *co_misc)
	{

		// test table <name> <max_records> <key_size> <test_number_data> <test_name_data>
		if (tokens.size() < 8)
		{
			co_misc->show_usage(tokens, "test table <name> <max_records> <extend_records> <key_size> <test_number_data> <test_name_data> <TABLE_TYPE>");
			return -1;
		};

		// set up the params
		std::stringstream ss_name(tokens.at(2));
		std::stringstream ss_max_records(tokens.at(3)); long l_max_records; ss_max_records >> l_max_records;
		std::stringstream ss_next_records(tokens.at(4)); long l_next_records; ss_next_records >> l_next_records;
		std::stringstream ss_key_size(tokens.at(5)); long l_key_size; ss_key_size >> l_key_size;
		std::stringstream ss_number_data(tokens.at(6)); long l_number_data; ss_number_data >> l_number_data;
		std::stringstream ss_name_data(tokens.at(7));
		std::stringstream ss_table_type(tokens.at(8)); long l_table_type; ss_table_type >> l_table_type;

		std::stringstream ss_buf;

		reeltm_complex::table *o_table = new reeltm_complex::table();
		long recno1;
		long recno2;
		long recno3;
		char lock_str[] = "LOCKED RECORD";
		char edit_str[] = "EDITED RECORD";
		char delete_str[] = "DELETED RECORD";

		std::vector<long> recnos1;
		std::vector<long> recnos2;

		co_misc->show_test("CREATING TABLE OF", l_max_records, "records");
		co_misc->show_test("OF", l_table_type, "table type");
		co_misc->show_test("OF", l_key_size, "key size");
		co_misc->show_test("FOR", ss_name.str().c_str());

		// create the table
		o_table->create_table((char *)ss_name.str().c_str(), l_max_records, l_key_size, (reeltm_simple::t_pool_type)l_table_type, true, l_max_records);

		co_misc->show_test("ADDING TOTAL RECORDS OF", l_max_records, "records");

		// add some records
		for (long i=1; i<=l_max_records; i++)
		{
			ss_buf << ss_name_data.str() << " " << (i);
			recno3 = o_table->add_record(i, (char *)ss_buf.str().c_str(), ss_buf.str().size(), FD_NO_MIME_TYPE);
			o_table->commit_record(recno3);
			ss_buf.str("");
		}

		// update the str part
		o_table->update_record(4, delete_str, sizeof(delete_str));

		// now delete the 4th record
		o_table->delete_record(4, false);

		// now update a record, number only
		o_table->update_record(2, l_number_data);

		// update the str part
		o_table->update_record(2, edit_str, sizeof(edit_str));

		// now update a record again
		o_table->update_record(3, lock_str, sizeof(lock_str));

		// now lock a record
		o_table->lock(3, true);

		// now search for a record
		o_table->findrec(l_number_data, recnos1);
		recno1 = recnos1.at(0);

		// show the results
		co_misc->show_test("TEST FIND RECORD BY NUMBER", recno1, 2);

		// search for the record again
		o_table->findrec(lock_str, recnos2);
		recno2 = recnos2.at(0);

		// show the results
		co_misc->show_test("TEST FIND RECORD BY NAME", recno2, 3);

		o_table->destroy_table();

		delete o_table;

		return 0;

	};
	// ----------------------------------------------------------------------------------------------------
	
	int testcase::test_machine(std::vector<std::string>& tokens, reeltm_core::misc *co_misc)
	{
		long testlong;
		int testint;
		short int testshortint;

		uint8_t int8;
		uint16_t int16;
		uint32_t int32;
		uint64_t int64;

		reeltm_simple::list::t_list mylist;

		co_misc->show_test("MACHINE LONG SIZE", sizeof(testlong), "bytes");
		co_misc->show_test("MACHINE INT SIZE", sizeof(testint), "bytes");
		co_misc->show_test("MACHINE SHORT INT SIZE", sizeof(testshortint), "bytes");

		co_misc->show_test("MACHINE UINT8", sizeof(int8), "bytes");
		co_misc->show_test("MACHINE UINT16", sizeof(int16), "bytes");
		co_misc->show_test("MACHINE UINT32", sizeof(int32), "bytes");
		co_misc->show_test("MACHINE UINT64", sizeof(int64), "bytes");

		co_misc->show_test("LIST RECORD T_LIST SIZE", sizeof(mylist), "bytes");
		co_misc->show_test("MAXIMUM LONG VALUE", std::numeric_limits<long>::max(), "size");
		//co_misc->show_test("MAXIMUM UNSIGNED LONG VALUE", std::numeric_limits<unsigned long>::max(), "size");
		co_misc->show_test("MAXIMUM INT VALUE", std::numeric_limits<int>::max(), "size");
		co_misc->show_test("MAXIMUM UNSIGNED INT VALUE", std::numeric_limits<unsigned int>::max(), "size");
		co_misc->show_test("MUTEX SIZE", sizeof(reeltm_core::lock::t_mutex), "bytes");

		co_misc->show_test("PAGE SIZE", sysconf(_SC_PAGE_SIZE), "bytes");

		return 0;
	};
	// ----------------------------------------------------------------------------------------------------
};
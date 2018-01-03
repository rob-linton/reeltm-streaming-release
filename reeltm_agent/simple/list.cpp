//
// Created by rob on 21/12/17.
//

#include "list.h"

namespace reeltm_simple {

    // ----------------------------------------------------------------------------------------------------
    list::list() {

        co_lock = new reeltm_core::lock();
        co_shmem = new reeltm_core::shared_memory();

        c_allow_find = true;
        c_allow_locks = true;

    };
    // ----------------------------------------------------------------------------------------------------
    list::~list() {

        delete co_lock;
        delete co_shmem;

        c_list_ok = false;

    }

    // ----------------------------------------------------------------------------------------------------
    long list::calc_memory_required(long record_size, long max_records, long freelist_records)
    {
        long retval;

        retval = (record_size * max_records) + sizeof(t_list_header) + (freelist_records * calc_freelist_record_size());

        return retval;
    };
    // ----------------------------------------------------------------------------------------------------
    int list::create_list(void *p_start, long record_size, long max_records, long freelist_records)
    {
        void *p_my_list;
        long count;
        char initchar;
        long my_list_size;
        //long my_count = 0;
        reeltm_core::misc *o_misc = new reeltm_core::misc();
        //long memory_required_rounded; 

        // if the freelist_records = 0 then set it to 1 so we have at least 1 lock
        if (freelist_records == 0) freelist_records = 1;
        if (freelist_records > max_records) freelist_records = max_records;

        strcpy(&initchar, "");

        // get the list size
        my_list_size = calc_memory_required(record_size, max_records, freelist_records);

        // now set the list size


        // make sure the record_size is = or biggger than the t_list_header record type
        // dont need to do this any more
        //if (record_size < (long) sizeof(t_list_header)) throw FD_SIMPLE_LIST_RECORD_SIZE_TOO_SMALL;

        cp_start = p_start;
        c_record_size = record_size;
        c_max_records = max_records;
        c_freelist_records = freelist_records;
        //c_name_size = record_size - sizeof(t_list); 

        // set the start location of the freellist records
        cp_start_freelist = calc_start_freelist();

        // get the freelist record size
        c_freelist_record_size = calc_freelist_record_size();

        // set the start location for the data
        cp_start_data = calc_start_data();

        // check for some basic errors
        if (freelist_records > max_records)
            reeltm_core::misc::log_error("LIST::CREATE_LIST", FD_SIMPLE_LIST_TOO_MANY_FREELIST_RECORDS, true);


        // set the start loc
        p_my_list = cp_start;
        cp_list_header = (t_list_header *)cp_start;

        // set the first record to a header record
        init_header_record( (t_list_header *) p_my_list, LIST_HEADER, co_lock, c_max_records, c_record_size, c_freelist_records, my_list_size);

        // move to the free list start
        p_my_list = cp_start_freelist;


        // now setup the freelist
        for (count = 0; count < freelist_records; count++)
        {

            // now set up the free list
            init_freelist_record( (t_list_freelist *) p_my_list, co_lock);

            // move the pointer
            p_my_list = (char *) p_my_list + c_freelist_record_size;


        }

        // now loop through the rest of the records and initilise them

        // move to the start of the data
        //p_my_list = cp_start_data;

        // move to the last record
        p_my_list = (char *)cp_start_data + (max_records * c_record_size) - c_record_size;

        //o_misc->show_test("CREATING LIST OF", max_records, "records");

// no longer put them on the freelist, use the HWM to begin with

		// deduct the freelist and header records from the number of total records asked for
		for ( count = max_records; count >= 1; count--) 
		{
			
			//init_simple_record( (t_list_simple *) p_my_list, LIST_NEW_BLANK);
			init_record((t_list *) p_my_list, LIST_DELETED, LIST_UNLOCKED, co_lock, false, &initchar, 0, 0);
			
			// push the record onto the delete list
			//safe_push_linked_list(count);
			
			// move the next record
			p_my_list = (char *) p_my_list - c_record_size;

		};

//		o_misc->show_test("  records left ", count, "recs");

        // the list is ok
        c_list_ok = true;

        delete o_misc;

        return 0;

    };
    // ----------------------------------------------------------------------------------------------------
    void list::attach_list(void *p_start)
    {
        void *p_my_list;

        // set the start loc
        p_my_list = p_start;
        cp_start = p_start;
        cp_list_header = (t_list_header *)cp_start;

        // get the max records and set the class property
        c_max_records = ((t_list_header *) p_my_list)->max_records;

        // get the record size
        c_record_size = ((t_list_header *) p_my_list)->record_size;

        // get the freelist records
        c_freelist_records = ((t_list_header *) p_my_list)->freelist_records;

        // get the size of the name
        //c_name_size = c_record_size - sizeof(t_list);

        // get the freelist record size
        c_freelist_record_size = calc_freelist_record_size();

        // set the start location of the freelist records
        cp_start_freelist = calc_start_freelist();

        // set the start location for the data
        cp_start_data = calc_start_data();

        // the list is ok
        c_list_ok = true;

    };
    // ----------------------------------------------------------------------------------------------------	
    void list::set_flag(void *p_list, reeltm_core::t_flag p_flag)
    {

        // set the flag
        strncpy(((t_list *)p_list)->flag, p_flag, 1);

    };

    // ----------------------------------------------------------------------------------------------------	
    void list::get_flag(void *p_list, reeltm_core::t_flag p_flag)
    {

        // set the flag
        strncpy(p_flag, ((t_list *)p_list)->flag, 1);

    };
    // ----------------------------------------------------------------------------------------------------	
    void list::set_lock_flag(void *p_list, const reeltm_core::t_flag lock_flag)
    {

        // set the flag
        strncpy(((t_list *)p_list)->lock_flag, lock_flag, 1);

    };

    // ----------------------------------------------------------------------------------------------------	
    void list::get_lock_flag(void *p_list, reeltm_core::t_flag lock_flag)
    {

        // get the lock flag
        strncpy(lock_flag, ((t_list *)p_list)->lock_flag, 1);

    };
    // ----------------------------------------------------------------------------------------------------	
    long list::get_max_records()
    {
        return c_max_records;
    };
    // ----------------------------------------------------------------------------------------------------	
    long list::get_freelist_records()
    {
        return c_freelist_records;
    };
    // ----------------------------------------------------------------------------------------------------	
    long list::get_free_records()
    {
        long used_records;
        long max_records;
        long free_records;

        used_records = ((t_list_header *) cp_start)->high_water_mark;
        max_records = ((t_list_header *) cp_start)->max_records;

        free_records = max_records - used_records;

        return free_records;
    };
    // ----------------------------------------------------------------------------------------------------	
/*
	void list::init_simple_record(t_list_simple *p_list, reeltm_core::t_flag p_flag)
	{
		// first zero out the record
		memset(p_list, 0, c_record_size);
		
		// set the flag
		strncpy(p_list->flag, p_flag, 1);

	};
*/
    // ----------------------------------------------------------------------------------------------------	
    void list::init_record(t_list *p_list, const reeltm_core::t_flag p_flag, const reeltm_core::t_flag lock_flag, reeltm_core::lock *o_lock, bool setlock, char *name, long number, unsigned short int pool_no)
    {

        // first zero out the record
        memset(p_list, 0, c_record_size);

        // set the flag
        strncpy(p_list->flag, p_flag, 1);

        // set the flag
        strncpy(p_list->lock_flag, lock_flag, 1);

        // if the name is nil then set it to \0
        if (name == NULL)
        {
            strcpy(name, "");
        };

        // copy in the name
        // *** name is a pointer to nothing, trying to set it to /0 will overwrite the next record
        //strcpy(p_list->name, name);

        // set the number to 0
        p_list->number = number;

        // set the pool number to 0
        p_list->pool_no = pool_no;

    };
    // ----------------------------------------------------------------------------------------------------
    void list::init_header_record(t_list_header *p_list, const reeltm_core::t_flag p_flag, reeltm_core::lock *o_lock, long max_records, long record_size, long freelist_records, long list_size)
    {
        int retval;

        // first zero out the record
        // *** we no longer do this as we wish to persist any information that lives in the header
        //memset(p_list, 0, c_record_size - sizeof(long));

        // set the first record to the header record
        strncpy(p_list->flag, p_flag, 1);

        strcpy(p_list->list_name, "LIST");

        // now init the mtex
        retval = o_lock->attach(&(p_list->mutex), true);
        if (retval != 0)
        {
            reeltm_core::misc::log_error("SIMPLE_LIST:INIT_HEADER_RECORD", retval, FD_UNABLE_TO_ATTACH_LOCK, true);
        }

        // set the list size
        p_list->list_size = list_size;

        // set the max records
        p_list->max_records = max_records;

        // set the record size
        p_list->record_size = record_size;

        // set the freelist records
        p_list->freelist_records = freelist_records;

        // set the initial high water mark
        p_list->high_water_mark = 0;

        // set the delete list 
        p_list->delete_list = 0;

        // set the delete count
        p_list->delete_count = 0;

        // set the rollback
        p_list->rollback1 = 0;
        p_list->rollback2 = 0;
        p_list->rollback3 = 0;
        p_list->rollback4 = 0;


    };

    // ----------------------------------------------------------------------------------------------------
    void list::init_freelist_record(t_list_freelist *p_list, reeltm_core::lock *o_lock)
    {
        int retval;

        // first zero out the record
        //memset(p_list, 0, c_record_size);

        // set the first record to the freelist record
        //strncpy(p_list->flag, p_flag, 1);

        // now init the mtex
        retval = o_lock->attach(&(p_list->mutex), true);

        if (retval != 0)
        {
            reeltm_core::misc::log_error("SIMPLE_LIST:INIT_FREELIST_RECORD", retval, FD_UNABLE_TO_ATTACH_LOCK, true);
        }

        // set the number to 0
        //p_list->f1 = 0;

    };
    // ----------------------------------------------------------------------------------------------------
    void *list::addrec()
    {
        return addrec(FD_NO_MIME_TYPE);
    };
    // ----------------------------------------------------------------------------------------------------
    void *list::addrec(const reeltm_core::t_mime_type mime_type)
    {
        void *p_record;
        int retval;
        long recno;
        char initchar;

        // first check if there is a deleted record in the deleted list
        recno = safe_pop_linked_list();

        // if this comes back = 0 then get a recno from the hwm
        if (recno == 0 )
        {

            // if we get here then there are no records in the deleted list
            // so use the hwm and get the next record
            recno = get_recno_from_hwm();

            // exit if we still can't get one	
            if (recno == 0)
            {
                return NULL;
            }

            // get the pointer
            p_record = findrec(recno);

            // now init it
            strcpy(&initchar, "");
            init_record((t_list *) p_record, LIST_DELETED, LIST_UNLOCKED, co_lock, false, &initchar, 0, 0);

        }
        else {

            // check the high water mark, and raise it if it needs it
            check_high_water_mark(recno);

            // get the pointer
            p_record = findrec(recno);
        };

        // empty slot found
        if (p_record != NULL)
        {
            //std::cout << "locking record in addrec " << recno << "\n";

            // lock the record
            // we dont initiliase the lock any more
            retval = lock(p_record, true, false);

            //std::cout << "locking record in addrec retval = " << retval << "\n";

            // now clear the number since we use it for the linked list
            ((t_list *) p_record)->number = 0;

            // now set the mime_type
            ((t_list *) p_record)->mime_type = mime_type;

        } else
        {
            // return NULL if we could not find one
            return NULL;
        };

        // now return the location of the new record
        return p_record;

    };
    // ----------------------------------------------------------------------------------------------------
    void list::commit_rec(void *p_rec, const char p_flag[2])
    {

        int retval;

        // set the flag
        strncpy( ((t_list *)p_rec)->flag, p_flag, 1);

        // unlock the record
        retval = unlock(p_rec);

        //std::cout << "in list commit rec, retval for unlock = " << retval << "\n";

    };
    // ----------------------------------------------------------------------------------------------------
    void list::allow_find(bool flag)
    {
        c_allow_find = flag;
    };
    // ----------------------------------------------------------------------------------------------------
    void *list::findrec(const reeltm_core::t_flag findflag, char *findstring)
    {
        void *p_record;

        p_record = findrec(findflag, findstring, NULL, 0);

        return p_record;
    };
    // ----------------------------------------------------------------------------------------------------
    void *list::findrec(const reeltm_core::t_flag findflag, char *findstring, void *p_start, long offset)
    {
        bool found;
        long count;
        long high_water_mark;
        void *p_high_water_mark;
        void *p_name;
        void *p_record_offset;

        // check to see if we allow this functionlity
        if (! c_allow_find) return NULL;

        // create a pointer variable of type void
        void *p_record;

        // get a pointer to the high water mark
        high_water_mark = c_high_water_mark();
        p_high_water_mark = findrec(high_water_mark);

        // set the start location for the start record
        if (p_start == NULL)
            p_record = cp_start_data;
        else
            p_record = (char *)p_start + c_record_size;

        // now loop through the list until we get to the end record
        found = false;
        count = 0;
        while (found == false)
        {
            // get a pointer to the start of the name record
            p_name = &((t_list *)p_record)->name;

            // now set the offset
            p_record_offset = (char *)p_name + offset;

            // if we found what we were looking for then exit
            //if (strcmp(((t_list *) p_record)->name, findstring) == 0 and strncmp(((t_list *) p_record)->flag, findflag, 1) == 0)
            if (strcmp((char *)p_record_offset, findstring) == 0 and strncmp(((t_list *) p_record)->flag, findflag, 1) == 0)
            {
                found = true;

                // return a pointer to the current record
                return p_record;
            };

            // increment the count 
            count++;

            // if we get to the end of the list and we haven't found it yet then exit with a not found
            if (count == c_high_water_mark() || count >= c_max_records || p_record >= p_high_water_mark)
            {
                found = false;
                return NULL;
            };

            // also increment to the next record
            p_record = (char *) p_record + c_record_size;

        };

        return NULL;

    };
    // ----------------------------------------------------------------------------------------------------
    void *list::findrec(const reeltm_core::t_flag findflag, long findnumber)
    {
        void *p_record;

        p_record = findrec(findflag, findnumber, NULL, -1);

        return p_record;
    };
    // ----------------------------------------------------------------------------------------------------	
    void *list::findrec(const reeltm_core::t_flag findflag, long findnumber, void *p_start, long offset)
    {
        return findrec(findflag, findnumber, LIST_EQUALS, p_start, offset);
    };
    // ----------------------------------------------------------------------------------------------------
    void *list::findrec(const reeltm_core::t_flag findflag, long findnumber, const char *findfunction, void *p_start, long offset)
    {
        bool found;
        long count;
        long high_water_mark;
        void *p_high_water_mark;
        void *p_name;
        void *p_record_offset;

        // check to see if we allow this functionlity
        if (! c_allow_find) return NULL;

        // create a pointer variable of type t_simple_list
        void *p_record;

        // get a pointer to the high water mark
        high_water_mark = c_high_water_mark();
        p_high_water_mark = findrec(high_water_mark);

        // set the start location for the start record
        if (p_start == NULL)
            p_record = cp_start_data;
        else
            p_record = (char *)p_start + c_record_size;

        // now loop through the list until we get to the end record
        found = false;
        count = 0;
        while (found == false)
        {
            if (offset < 0)
            {
                // there is no offset as we are looking in the number field
                p_record_offset = &((t_list *) p_record)->number;
            }
            else
            {
                // get a pointer to the start of the name record
                p_name = &((t_list *)p_record)->name;

                // now set the offset
                p_record_offset = (char *)p_name + offset;
            };

            // what find function should we use
            if (strcmp(findfunction, LIST_GREATER_THAN)==0)
            {
                // if we found what we were looking for then exit
                if ( *((long *) p_record_offset) >= findnumber and strncmp(((t_list *) p_record)->flag, findflag, 1) == 0)
                {
                    found = true;

                    // return a pointer to the current record
                    return p_record;
                };
            }
            else if (strcmp(findfunction, LIST_LESS_THAN)==0)
            {
                // if we found what we were looking for then exit
                if ( *((long *) p_record_offset) <= findnumber and strncmp(((t_list *) p_record)->flag, findflag, 1) == 0)
                {
                    found = true;

                    // return a pointer to the current record
                    return p_record;
                };
            }
            else
            {
                // if we found what we were looking for then exit
                if ( *((long *) p_record_offset) == findnumber and strncmp(((t_list *) p_record)->flag, findflag, 1) == 0)
                {
                    found = true;

                    // return a pointer to the current record
                    return p_record;
                };
            }


            // increment the count 
            count++;

            // if we get to the high water mark then we have not found it so exit
            if (count == c_high_water_mark() || count >= c_max_records || p_record >= p_high_water_mark)
            {
                found = false;
                return NULL;
            };

            // also increment to the next record
            p_record = (char *) p_record + c_record_size;

        };

        return NULL;

    };
    // ----------------------------------------------------------------------------------------------------
    void *list::findrec(long recno)
    {
        void *p_my_rec = NULL;

        // we ignore the header record and the freelist records
        // the 1st record is record number 1

        // make sure we dont go past the end of the list
        if (recno <= c_max_records && recno > 0)
        {
            p_my_rec = (char *) cp_start_data + ((recno - 1) * c_record_size);
        };

        return p_my_rec;

    };
    // ----------------------------------------------------------------------------------------------------
    long list::findrec(void *p_rec)
    {
        long my_recno;
        long size;

        // if it is zero then just exit
        if (p_rec == NULL) return 0;

        // first get the size of the list up to this point
        size = (char *)p_rec - (char *)cp_start_data;

        // now divide this by the size
        my_recno = size / c_record_size;

        // and return it
        return my_recno + 1;
    };
    /*
    // ----------------------------------------------------------------------------------------------------
    void *list::findrec(reeltm_core::t_flag findflag, long findnumberlow, long findnumberhigh)
    {
        bool found;
        long count;
        
        // check to see if we allow this functionlity
        if (! c_allow_find) return NULL;
        
        // create a pointer variable of type t_simple_list
        void *p_record;
        
        // set the start location for the start record
        p_record = cp_start;
        
        // now loop through the list until we get to the end record
        found = false;
        count = 0;
        while (found == false)
        {

            // if we found what we were looking for then exit
            if (((t_list *) p_record)->number >= findnumberlow and ((t_list *) p_record)->number <= findnumberhigh and strncmp(((t_list *) p_record)->flag, findflag, 1) == 0)
            {
                found = true;
                
                // return a pointer to the current record
                return p_record;
            };
            
            
            // increment the count 
            count++;
            
            // if we get to the high water mark then we haven't found it, so exit
            if (count == c_high_water_mark() || count >= c_max_records)
            {
                found = false;
                return NULL;
            };			
            
            // also increment to the next record
            p_record = (char *) p_record + c_record_size;
            
        };
        
        return NULL;
        
    };
     */
/*
	// ----------------------------------------------------------------------------------------------------	
	void *list::get_freelist_record()
	{
		void *p_rec;
		long returnval;
		
		// set up the loop to continue to attempt to get a freelist record
		while (true)
		{
			// try to get e freelist record
			p_rec = get_freelist_record_ptr();
			
			// if it is null then increase the high water mark and try again
			if (p_rec == NULL)
			{
				// we failed to get a freelist record, so move the high water mark down
				returnval = move_high_water_mark();
				
				// now check the return of the hwm, if it = -1 then the table is full
				if (returnval == FD_SIMPLE_LIST_TABLE_FULL) 
				{
					return NULL;
				};
			} else
			{
				// we found one so we return it
				return p_rec;
			};
		};
	};


	// ----------------------------------------------------------------------------------------------------	
	void *list::get_freelist_record_ptr()
	{
		long rec_offset = 0;
		long count;
		long count2;
		int returnval;
		long *p_long;
		void *p_my_rec;
		void *p_rec;
		
				
		// the freelist record should be the second record
		// so loop looking for a free one
		
		p_my_rec = cp_start_freelist;
		
		for ( count = 0; count < c_freelist_records; count++) 
		{

			// lock this record
			returnval = internal_lock(p_my_rec, true, false);
			
			// recover on error by making sure we clear the lock
			if (returnval != 0) 
			{
				// unlock th record
				internal_unlock(p_my_rec);
				
				return NULL;
			};
			
			// set the frec start
			p_long = &(((t_list_freelist *) p_my_rec)->f1); 
			
			
			// loop through each of the freelist entries
			for (count2 = 0; count2 < c_get_freelist_record_count; count2++) {
				
				if (*p_long != 0) {
						
					// set the offset
					rec_offset = *p_long;
					
					// now null out the freelist record as we have now used it
					*p_long = 0;
					
					// unlock it
					internal_unlock(p_my_rec);
					
					// now break;
					break;
				} else
				{
					// now move it slong to the next one
					p_long++;
				};
			};
			
			
			if (rec_offset != 0) 
			{
				// we found one so break and exit
				break;
			} else 
			{
				// if we got here then we did not find one, so unlock the record and continue
				internal_unlock(p_my_rec);				
			};

			// move to the next freelist record
			p_my_rec = (char *)p_my_rec + c_freelist_record_size;

		};

		// if we found one then return it
		if (rec_offset != 0 ) 
		{
			
			// now add the offset to the start of the record
			p_rec = (char *) cp_start_data + ((rec_offset - 1) * c_record_size);
			
			// now return it
			return p_rec;
			
		} else
		{
			// return null, not found
			return NULL;
		};
			
	};
*/
    // ----------------------------------------------------------------------------------------------------	
    void list::check_high_water_mark(long recno)
    {
        int returnval;

        long current_high_water_mark;
        reeltm_core::lock::t_mutex *p_mutex;

        // get the current high water mark
        current_high_water_mark = ((t_list_header *) cp_start)->high_water_mark;

        // check the old value to the new value
        if (current_high_water_mark < recno)
        {
            // the new recno is greater so update it

            // lock the header

            // get the start of the header lock
            p_mutex = &((t_list_header *) cp_start)->mutex;

            // lock the header record
            returnval = co_lock->attach(p_mutex, false);
            if (returnval != 0)
            {
                reeltm_core::misc::log_error("LIST:CHECK_HIGH_WATER_MARK", returnval, FD_UNABLE_TO_ATTACH_LOCK, true);
            }


            returnval = co_lock->setlock(true);
            if (returnval != 0)
            {
                reeltm_core::misc::log_error("LIST:CHECK_HIGH_WATER_MARK", FD_UNABLE_TO_LOCK_RECORD, true);
            }

            // now check it again
            current_high_water_mark = ((t_list_header *) cp_start)->high_water_mark;

            // checking again
            if (current_high_water_mark < recno)
            {
                // it is still lower so raise it
                ((t_list_header *) cp_start)->high_water_mark = recno;
            }

            // unlock it and exit
            returnval = co_lock->unlock();

            if (returnval != 0)
            {
                reeltm_core::misc::log_error("LIST:CHECK_HIGH_WATR_MARK", FD_UNABLE_TO_UNLOCK_RECORD, true);
            }

            return;
        }

    };

    // ----------------------------------------------------------------------------------------------------	
    long list::get_recno_from_hwm()
    {
        int returnval;

        long current_high_water_mark;
        reeltm_core::lock::t_mutex *p_mutex;

        // lock the header

        // get the start of the header lock
        p_mutex = &((t_list_header *) cp_start)->mutex;

        // lock the header record
        returnval = co_lock->attach(p_mutex, false);
        if (returnval != 0)
        {
            reeltm_core::misc::log_error("LIST:GET_RECNO_FROM_HWM", returnval, FD_UNABLE_TO_ATTACH_LOCK, true);
        }

        returnval = co_lock->setlock(true);
        if (returnval != 0)
        {
            reeltm_core::misc::log_error("LIST:GET_RECNO_FROM_HWM", FD_UNABLE_TO_LOCK_RECORD, true);
        }

        // now get the current hwm
        current_high_water_mark = ((t_list_header *) cp_start)->high_water_mark;

        // increment it
        ((t_list_header *) cp_start)->high_water_mark = ++current_high_water_mark;

        // unlock it and exit
        returnval = co_lock->unlock();

        if (returnval != 0)
        {
            reeltm_core::misc::log_error("LIST:GET_RECNO_FROM_HWM", FD_UNABLE_TO_UNLOCK_RECORD, true);
        }

        return current_high_water_mark;

    };


/*
	// ----------------------------------------------------------------------------------------------------	
	// move the high water mark
	int list::move_high_water_mark()
	{
		long count;
		long count2;
		long freecount = 0;
		long usedcount = 0;
		void *p_rec;
		long *p_long;
		void *p_current_hwm;
		long current_record_number;
		t_list_freelist *p_my_freelist;
		
		// lock the header record
		// we know it is the first record, so we can use the start location of the list
		internal_lock(cp_start, true, false);
		
		// start at the beginning of the freelist
		p_rec = cp_start_freelist;
		
		// lock all of the freelist records
		for (count = 0; count < c_freelist_records; count++) 
		{
			
			// now lock it
			internal_lock(p_rec, true, false);
	
			// add the freelist record size
			p_rec = (char *) p_rec + c_freelist_record_size;
			
		};
		
		// now reset to the start
		p_rec = cp_start_freelist;
		
		// now count how many freelist entries are left
		// lock all of the freelist records
		for (count = 0; count < c_freelist_records; count++) 
		{
			
			// set a type freelist to aid dubugging
			p_my_freelist = (t_list_freelist *) p_rec;
			
			// set the frec start
			p_long = &(((t_list_freelist *) p_rec)->f1);   // this is insane  
			
			// set the first record after the HWM
			p_current_hwm = (char *) cp_start_data + ((c_high_water_mark()) * c_record_size);
			
			// set the start freelist value so we remember it
			current_record_number = c_high_water_mark();
			
			// loop through each of the freelist entries
			for (count2 = 0; count2 < c_get_freelist_record_count; count2++) {
				
				// if it == 0 then we have a free one
				// so fill it up
				if (*p_long == 0) {
			
					// at this point check to determine if we have moved beyond the end of the segment
					if ( current_record_number >= (c_max_records) ) {
						// we have reached the end of the memory segment
						// so break both loops
						
						// break the outer loop
						count = c_freelist_records;
						
						// set freecount to show table full error
						if  (freecount == 0 and usedcount == 0) {
							freecount = FD_SIMPLE_LIST_TABLE_FULL;
						};
						
						// break the inner loop
						break;
					}; 
					
					// we have found one so increment the counter
					freecount++;
					
					// increment the record number
					current_record_number++;
					
					// set the flag to pending
					strcpy(((t_list *) p_current_hwm)->flag, LIST_IN_FREELIST);
					
					// update the freelist record with the new freelist record
					*p_long = current_record_number;
					
					// increment the hwm in the header
					((t_list_header *) cp_start)->high_water_mark = ((t_list_header *) cp_start)->high_water_mark + 1;
					
					// increment the current hwm by one
					p_current_hwm = (char *) p_current_hwm + c_record_size;
				} else
				{
					// we have found a used slot
					usedcount++;
				};
				
				// now move it slong to the next one
				p_long++;
			};
			
			// we are already at the header so add the std record size
			p_rec = (char *) p_rec + c_freelist_record_size;

		};
		
		// reset the start
		p_rec = cp_start_freelist;
		
		// unlock the freelist records
		for (count = 0; count < c_freelist_records; count++) 
		{

			// now unlock it
			internal_unlock(p_rec);

			// add the std record size
			p_rec = (char *) p_rec + c_freelist_record_size;

			
		};
		
		// unlock the header record
		internal_unlock(cp_start);
		
		// return the number of records filled
		return freecount;
	};
*/
/*
	// ----------------------------------------------------------------------------------------------------	
	long list::get_freelist_record_count()
	{
		//long freespace;
		long numrecs;
		
		// we get the number of freelist record entries per record
		//freespace = c_record_size - sizeof(t_list);
		
		// numrecs
		//numrecs = floor(freespace / sizeof(long));
		
		// this is now hard coded to 5 records
		// make sure you change the t_freelist_list definition if the number here is changed
		numrecs = c_get_freelist_record_count;
		
		return numrecs;
	};
*/
    // ----------------------------------------------------------------------------------------------------
    //long list::get_name_size()
    //{
    //	return c_name_size;
    //};
/*
	// ----------------------------------------------------------------------------------------------------
	int list::insert_freelist_record(void *p_rec)
	{
		long rec_offset = 0;
		long count;
		long count2;
		int returnval;
		long *p_long;
		void *p_my_rec;
		
		
		// now we should be sitting on the first list record
		// the freelist record should be the second record
		// so loop looking for a free one
		
		// set the freelist start
		p_my_rec = cp_start_freelist;
		
		for ( count = 0; count < c_freelist_records; count++) 
		{
			
			// lock this record
			returnval = internal_lock(p_my_rec, true, false);
			
			// recover on error by making sure we clear the lock
			if (returnval != 0) 
			{
				// unlock the record
				internal_unlock(p_my_rec);
				
				return FD_UNABLE_TO_LOCK_RECORD;
			};
			
			// set the frec start
			p_long = &(((t_list_freelist *) p_my_rec)->f1);   // this is insane 
			
			
			// loop through each of the freelist entries
			for (count2 = 0; count2 < c_get_freelist_record_count; count2++) {
				
				if (*p_long == 0) {
					
					// set the offset
					//rec_offset = ((char *) p_rec - (char *) cp_start_data) / c_record_size;  // *** could be dodgy ***
					rec_offset = findrec(p_rec);
					
					*p_long = rec_offset;
					
					// unlock it
					internal_unlock(p_my_rec);
					
					// now break;
					break;
				} else 
				{
					// go to the next slot
					p_long++;
				};
			};	

			if (rec_offset != 0) 
			{
				// we found one so break and exit
				break;
			} else 
			{
				// if we got here then we did not find one, so unlock the record and continue
				internal_unlock(p_my_rec);				
			};
			
			// move to the next freelist record
			p_my_rec = (char *) p_my_rec + c_freelist_record_size;
			
		};
		
		// if we found one then return it
		if (rec_offset != 0 ) 
		{
			
			// now return success
			return 0;
			
		} else
		{
			// return null, not found
			return FD_SIMPLE_LIST_ERROR_NO_FREELIST;
		};
		
	};
*/
    // ----------------------------------------------------------------------------------------------------
    void *list::find_first_empty_rec()
    {
        bool found;
        long count;

        // create a pointer variable of type t_simple_list
        void *p_record;

        // set the start location for the start record
        p_record = cp_start_data;

        // now loop through the list until we get to an empty record
        found = false;
        count = 0;
        while (found == false)
        {

            // if we found what we were looking for then exit
            // nb we need to typecast the void pointer to a t_list, then compare the flag value
            if ( strcmp(((t_list *) p_record)->flag, LIST_DELETED) == 0 or strcmp(((t_list *) p_record)->flag, LIST_NEW_BLANK) == 0)
            {
                found = true;

                // return a pointer to the current record
                return p_record;
            };

            // increment the count 
            count++;

            // if we get to the high water mark then exit as we haven't found one
            if (count == c_high_water_mark())
            {
                found = false;
                return NULL;
            };

            // also increment to the next record
            p_record = (char *) p_record + c_record_size;
        };

        return NULL;
    };
    // ----------------------------------------------------------------------------------------------------
    int list::delrec(void *p_rec)
    {
        int returnval;
        long recno;

        if (p_rec == NULL ) return -1;

        // lock the record, wait a bit if we need to
        returnval = lock(p_rec, true, false);

        if (returnval != 0)
        {
            // do this just in case
            unlock(p_rec);

            return FD_UNABLE_TO_LOCK_RECORD;
        };

        // set the flag to deleted
        strncpy(((t_list *) p_rec)->flag, LIST_DELETED, sizeof(reeltm_core::t_flag));

        // get the recno
        recno = findrec(p_rec);

        // now push it onto the deleted list
        safe_push_linked_list(recno);


/* ALL THE FREELIST STUFF HAS BEEN REMOVED
		
		// now add it to the freelist
		returnval = insert_freelist_record(p_rec);
		
		// if the returnval != 0 then we were unable to add the Freelist flag
		// so add the deleted flag instead
		if (returnval == 0)
		{
			// we added the record to the freelist ok so now set the flag to P
			strcpy(((t_list *) p_rec)->flag, LIST_IN_FREELIST);

		} else
		{
			// there was an error adding it to the freelist so it gets a deleted flag
			strcpy(((t_list *) p_rec)->flag, LIST_DELETED);	
			
			// get the recno
			recno = findrec(p_rec);
			
			// now push it onto the deleted list
			safe_push_linked_list(recno);
			
		};
*/
        // unlock the record
        unlock(p_rec);

        return 0;
    };
    // ----------------------------------------------------------------------------------------------------
    void list::updaterec(void *p_data, void *p_rec)
    {
        // lock the record, wait a bit if we need to
        lock(p_rec, true, false);

        // simple mem copy over an existing record
        memcpy(p_rec, p_data, c_record_size);

        // unlock the record
        unlock(p_rec);

    };
    // ----------------------------------------------------------------------------------------------------
    void list::allow_locks(bool flag)
    {
        c_allow_locks = flag;
    };
    // ----------------------------------------------------------------------------------------------------
    void list::safe_push_linked_list(const long recno)
    {
        long delete_list_recno;
        void *p_rec;
        reeltm_core::lock::t_mutex *p_mutex;
        int retval;

        if (recno == 0) return;

        // get the start of the header lock
        p_mutex = &((t_list_header *) cp_start)->mutex;

        // lock the header record
        retval = co_lock->attach(p_mutex, false);
        if (retval != 0)
        {
            reeltm_core::misc::log_error("LIST:SAFE_PUSH_LINKED_LIST", retval, FD_UNABLE_TO_ATTACH_LOCK, true);
        }

        retval = co_lock->setlock(true);
        if (retval != 0)
        {
            reeltm_core::misc::log_error("LIST:SAFE_PUSH_LINKED_LIST", FD_UNABLE_TO_LOCK_RECORD, true);
        }

        // check if there is an outstanding linked list update
        // if there is then fix it on the fly
        if ( ((t_list_header *) cp_start)->rollback1 == 1 )
        {
            // yes there is one outstanding, so fix it
            ((t_list_header *) cp_start)->delete_list = ((t_list_header *) cp_start)->rollback2;

            ((t_list_header *) cp_start)->delete_count = ((t_list_header *) cp_start)->rollback3;

            ((t_list_header *) cp_start)->rollback1 = 0;
        };

        // get the pointer to the record
        p_rec = findrec(recno);

        // get the header record
        delete_list_recno = ((t_list_header *) cp_start)->delete_list;

        // save this in the rollback record
        ((t_list_header *) cp_start)->rollback2 = delete_list_recno;

        // save the delete count
        ((t_list_header *) cp_start)->rollback3 = ((t_list_header *) cp_start)->delete_count;

        // now set the outstanding linked list update to 1
        ((t_list_header *) cp_start)->rollback1 = 1;

        // set the delete_list record to the new one
        ((t_list *) p_rec)->number = delete_list_recno;

        // set the old delete list record to the recently deleted record
        ((t_list_header *) cp_start)->delete_list = recno;

        // now increment the delete_count
        ((t_list_header *) cp_start)->delete_count++;

        // now clear the outstanding flag
        ((t_list_header *) cp_start)->rollback1 = 0;

        // now unlock it
        retval = co_lock->unlock();

        if (retval != 0)
        {
            reeltm_core::misc::log_error("LIST:SAFE_PUSH_LINKED_LIST", FD_UNABLE_TO_UNLOCK_RECORD, true);
        }
    };
    // ----------------------------------------------------------------------------------------------------		
    long list::safe_pop_linked_list()
    {
        long delete_list_recno;
        void *p_rec;
        long next_recno;
        reeltm_core::lock::t_mutex *p_mutex;
        t_list_header *p_list_start;
        int retval;


        p_list_start = (t_list_header *) cp_start;

        // get the start of the header lock
        p_mutex = &((t_list_header *) cp_start)->mutex;

        // lock the header record
        retval = co_lock->attach(p_mutex, false);
        if (retval != 0)
        {
            reeltm_core::misc::log_error("LIST:SAFE_POP_LINKED_LIST", retval, FD_UNABLE_TO_ATTACH_LOCK, true);
        }


        retval = co_lock->setlock(true);
        if (retval != 0)
        {
            reeltm_core::misc::log_error("LIST:SAFE_POP_LINKED_LIST", FD_UNABLE_TO_LOCK_RECORD, true);
        }


        try
        {

            // check if there is an outstanding linked list update
            // if there is then fix it on the fly
            if ( ((t_list_header *) cp_start)->rollback1 == 1 )
            {

                std::cout << "*** FIXING LINKED LIST***\n";

                // yes there is one outstanding, so fix it
                ((t_list_header *) cp_start)->delete_list = ((t_list_header *) cp_start)->rollback2;

                ((t_list_header *) cp_start)->delete_count = ((t_list_header *) cp_start)->rollback3;

                ((t_list_header *) cp_start)->rollback1 = 0;
            };



            // get the delete_list_record
            delete_list_recno = ((t_list_header *) cp_start)->delete_list;

            // if 0 then exit
            if (delete_list_recno == 0)
            {
                co_lock->unlock();

                return 0;
            };

            // get the pointer to the record
            p_rec = findrec(delete_list_recno);

            // get the next recno in the list
            next_recno = ((t_list *) p_rec)->number;



            // now set the rollback info
            // save this in the rollback record
            ((t_list_header *) cp_start)->rollback2 = ((t_list_header *) cp_start)->delete_list;

            // save the delete count
            ((t_list_header *) cp_start)->rollback3 = ((t_list_header *) cp_start)->delete_count;


            // now set the outstanding linked list update to 1
            ((t_list_header *) cp_start)->rollback1 = 1;


            // set the header delete list record to this one
            ((t_list_header *) cp_start)->delete_list = next_recno;



            // now increment the delete_count
            ((t_list_header *) cp_start)->delete_count--;

            // now set the outstanding linked list update to 1
            ((t_list_header *) cp_start)->rollback1 = 0;


        }
        catch (...)
        {
            // now unlock it
            co_lock->unlock();

            std::cout << "ERROR caught\n";

            return 0;

        }

        // now unlock it
        retval = co_lock->unlock();
        if (retval != 0)
        {
            reeltm_core::misc::log_error("LIST:SAFE_POP_LINKED_LIST", FD_UNABLE_TO_UNLOCK_RECORD, true);
        }


        // now return the recno of the new record
        return delete_list_recno;

    };
    // ----------------------------------------------------------------------------------------------------
    int list::lock(void *p_rec, bool wait, bool init)
    {
        int returnval;
        int loop_long;
        int loop_short;

        // for the moment we allow breaking of stale locks only when we wait for a lock
        // otherwise we dont allow it


        // see if we allow locks
        // return a success flag but exit early
        if (! c_allow_locks) return 0;


        // check whether we wait
        if (wait)
        {
            // we have decided to wait so we enter the long loop
            for (loop_long = 0; loop_long < LOOP_LONG_COUNT; loop_long++)
            {

                // attempt to lock the resource
                returnval = internal_rolling_lock(p_rec, init, true);


                if (returnval == 0)
                {
                    // if we got the lock then exit
                    return 0;

                } else
                {
                    // now we enter out tight loop to hopefully get the lock in the first spin
                    for (loop_short = 0; loop_short < LOOP_SHORT_COUNT; loop_short++)
                    {
                        // try again
                        returnval = internal_rolling_lock(p_rec, init, true);

                        if (returnval == 0)
                        {
                            // if we got the lock in the tight loop so exit
                            return 0;
                        } else
                        {
                            // wait a bit and then try again
                            usleep(LOOP_SHORT_TIME);
                        };
                    };

                };

                // now wait for 1 second
                usleep(LOOP_LONG_TIME);

            };

            // if it fell out of the loop then return an error

            std::cout << "timed out locking record\n";

            return FD_SIMPLE_TIMEOUT_LOCKING_RECORD;

        } else {

            // do not wait
            returnval = internal_rolling_lock(p_rec, init, true);

        };

        return returnval;

    };
    // ----------------------------------------------------------------------------------------------------
    int list::internal_lock(void *p_rec, bool wait, bool init)
    {
        int returnval;
/*
		t_list *p_list;
		void *p_mutex;
		
		// we are getting a void, so typecast it to a t_list record
		p_list = (t_list *) p_rec;
		
		// now get the mutex
		p_mutex = &(p_list->mutex);
		
		// attach the lock object
		co_lock->attach(p_mutex, init);
		
		// set the lock, wait a bit if we need to
		returnval = co_lock->setlock(true);
		
		// if it was locked successfully then set the lock_time
		if (returnval == 0)
			p_list->lock_time = reeltm_core::misc::get_usecs_since_epoch();
*/
        return returnval;
    };
    // ----------------------------------------------------------------------------------------------------
    int list::unlock(void *p_rec)
    {
        // see if we allow locks
        // return a success flag but exit early
        if (! c_allow_locks) return 0;

        return internal_rolling_unlock(p_rec);
        //return internal_unlock(p_rec);
    };
    // ----------------------------------------------------------------------------------------------------
    int list::internal_unlock(void *p_rec)
    {
        int returnval;
/*
		t_list *p_list;r
		void *p_mutex;r
				
		// we are getting a void, so typecast it to a t_list record
		p_list = (t_list *) p_rec;
		
		// now get the mutex
		p_mutex = &(p_list->mutex);
		
		// attach the lock object
		co_lock->attach(p_mutex, false);
		
		// unlock it
		returnval = co_lock->unlock();
		
*/
        return returnval;
    };
    // ----------------------------------------------------------------------------------------------------
    int list::internal_rolling_lock(void *p_rec, bool init, bool break_stale_lock)
    {
        long recno;
        long lock_recno;
        void *p_lock_rec;
        int returnval;
        reeltm_core::t_flag lock_flag;
        t_list *p_list;
        long current_time;

        reeltm_core::misc *o_misc = new reeltm_core::misc();

        // we are getting a void, so typecast it to a t_list record
        p_list = (t_list *) p_rec;

        // get the recno of this record
        recno = findrec(p_rec);

        current_time = o_misc->get_usecs_since_epoch();



        // get the recno of the rolling lock
        lock_recno = get_rolling_lock(recno, c_max_records, c_freelist_records);

        // now convert that to a pointer
        p_lock_rec = findrec_lock(lock_recno);

        // attach the lock object
        returnval = co_lock->attach(p_lock_rec, false);
        if (returnval != 0)
        {
            reeltm_core::misc::log_error("LIST:INTERNAL_ROLLING_LOCK", returnval, FD_UNABLE_TO_ATTACH_LOCK, true);
        }

        // set the lock, wait a bit if we need to
        returnval = co_lock->setlock(true);
        if (returnval != 0)
        {
            reeltm_core::misc::log_error("LIST:INTERNAL_ROLLING_LOCK", FD_UNABLE_TO_LOCK_RECORD, true);
        }

        // now get the value of the lock flag
        get_lock_flag(p_rec, lock_flag);

        // if it is already locked then scram
        if (strncmp(lock_flag, LIST_LOCKED, 1) == 0)
        {
            // if it is already locked, check the time since locked
            // if it over the default timeout of 600 seconds then break the lock


            if (current_time - p_list->lock_time > LOCK_TIMEOUT && break_stale_lock)
            {
                //std::cout << "+LOCK:" << current_time << ":" << recno << ":Already locked, but old\n";
                std::cout << "Stale lock was broken, current_time = " << current_time << " lock time = " << p_list->lock_time << " recno = " << recno << "\n";

                // the lock was stale, so break it
                // reset the lock_time
                p_list->lock_time = o_misc->get_usecs_since_epoch();

            }
            else
            {
                //std::cout << "+LOCK:" << current_time << ":" << recno << ":Already locked\n";

                // now unlock the rolling lock
                returnval = co_lock->unlock();

                if (returnval != 0)
                {
                    reeltm_core::misc::log_error("LIST:INTERNAL_ROLLING_LOCK", FD_UNABLE_TO_UNLOCK_RECORD, true);
                }
                delete o_misc;

                // it is already locked, so scram
                return FD_UNABLE_TO_LOCK_RECORD;
            };
        }
        else
        {

            //std::cout << "+LOCK:" << current_time << ":" << recno << ":Setting new lock\n";

            // or set the lock flag as it hasn't been set yet
            set_lock_flag(p_rec, LIST_LOCKED);

            // if it was locked successfully then set the lock_time
            p_list->lock_time = o_misc->get_usecs_since_epoch();

        };

        // now unlock the rolling lock
        returnval = co_lock->unlock();

        if (returnval != 0)
        {
            reeltm_core::misc::log_error("LIST:INTERNAL_ROLLING_LOCK", FD_UNABLE_TO_UNLOCK_RECORD, true);
        }
        delete o_misc;
        return returnval;


    };
    // ----------------------------------------------------------------------------------------------------
    int list::internal_rolling_unlock(void *p_rec)
    {
        long recno;
        long lock_recno;
        void *p_lock_rec;
        int returnval;
        reeltm_core::t_flag lock_flag;
        t_list *p_list;
        long current_time;

        reeltm_core::misc *o_misc = new reeltm_core::misc();


        // we are getting a void, so typecast it to a t_list record
        p_list = (t_list *) p_rec;

        // get the recno of this record
        recno = findrec(p_rec);

        current_time = o_misc->get_usecs_since_epoch();

        delete o_misc;

        //std::cout << "-LOCK:" << current_time << ":" << recno << "\n";

        // get the recno of the rolling lock
        lock_recno = get_rolling_lock(recno, c_max_records, c_freelist_records);

        // now convert that to a pointer
        p_lock_rec = findrec_lock(lock_recno);

        // attach the lock object
        returnval = co_lock->attach(p_lock_rec, false);
        if (returnval != 0)
        {
            reeltm_core::misc::log_error("LIST:INTERNAL_ROLLING_UNLOCK", returnval, FD_UNABLE_TO_ATTACH_LOCK, true);
        }

        // set the lock, wait a bit if we need to
        returnval = co_lock->setlock(true);
        if (returnval != 0)
        {
            reeltm_core::misc::log_error("LIST:INTERNAL_ROLLING_UNLOCK", FD_UNABLE_TO_UNLOCK_RECORD, true);
        }

        // now get the value of the lock flag
        get_lock_flag(p_rec, lock_flag);

        // if it is already locked then ok
        if (strncmp(lock_flag, LIST_LOCKED, 1) == 0)
        {
            // set the lock flag to unlocked
            set_lock_flag(p_rec, LIST_UNLOCKED);
        }
        else
        {
            // it wasn't locked, so do nothing
        };

        // now unlock the rolling lock
        returnval = co_lock->unlock();

        if (returnval != 0)
        {
            reeltm_core::misc::log_error("LIST:INTERNAL_ROLLING_UNLOCK", FD_UNABLE_TO_UNLOCK_RECORD, true);
        }


        return returnval;

    };
    // ----------------------------------------------------------------------------------------------------			
    long list::get_rolling_lock(long recno, long max_records, long freelist_records)
    {
        long lock_recno;

        // gets the number of the lock that handles that paticular rolling section
        lock_recno = round((freelist_records / max_records * recno) + 0.4);

        if (lock_recno == 0)
            lock_recno = 1;

        return lock_recno;

    };
    // ----------------------------------------------------------------------------------------------------
    void *list::findrec_lock(long lock_recno)
    {
        void *p_my_rec = NULL;

        // we ignore the header record and the freelist record is 1
        // the 1st record is record number 1

        // make sure we dont go past the end of the list
        if (lock_recno <= c_freelist_records )
        {
            p_my_rec = (char *) cp_start_freelist + ((lock_recno - 1) * c_freelist_record_size);
        };

        return p_my_rec;

    };
    // ----------------------------------------------------------------------------------------------------
    long list::c_high_water_mark()
    {
        long my_high_water_mark;


        // we get the high water mark directly from the shared memory segment as it changes
        // dynamically

        // we dont bother locking it as getting a single long from memory is automic
        my_high_water_mark = ((t_list_header *) cp_start)->high_water_mark;

        // now return it
        return my_high_water_mark;

    };
    // ----------------------------------------------------------------------------------------------------

    void list::set_list_size(long size)
    {
        // set the list size in the shmem
        ((t_list_header *) cp_start)->list_size = size;

    };

    // ----------------------------------------------------------------------------------------------------
    long list::get_list_size()
    {
        long my_size;

        // get the list size in the shmem
        my_size = ((t_list_header *) cp_start)->list_size;

        return my_size;

    };
    // ----------------------------------------------------------------------------------------------------
    void *list::get_list_start()
    {
        return cp_start;
    };
    // ----------------------------------------------------------------------------------------------------
    void list::destroy_list()
    {
        // destroy the list

        // set init ok to false
        c_list_ok = false;
    };
    // ----------------------------------------------------------------------------------------------------
    void *list::calc_start_data()
    {
        void *retval;

        retval = (char *) cp_start									// start of segment
                 + ( sizeof(t_list_header) )							// size of header record
                 + ( c_freelist_records *  calc_freelist_record_size() ); // size of freelist record * number of them 

        return retval;
    };
    // ----------------------------------------------------------------------------------------------------	
    long list::calc_freelist_record_size()
    {
        long retval;

        retval = sizeof(t_list_freelist);

        return retval;
    };
    // ----------------------------------------------------------------------------------------------------	
    void *list::calc_start_freelist()
    {
        void *retval;

        retval = (char *) cp_start									// start of segment
                 + ( sizeof(t_list_header) );

        return retval;

    };
    // ----------------------------------------------------------------------------------------------------
    bool list::init_ok()
    {
        bool result;

        result = true;
        if (c_list_ok == false) result = false;
        if (cp_start == NULL)  result = false;
        if (c_record_size == 0) result = false;
        if (c_max_records == 0) result = false;
        if (c_freelist_records == 0) result = false;

        return result;
    };
    // ----------------------------------------------------------------------------------------------------
    long list::get_data_size()
    {

        long data_size;

        data_size = c_record_size - sizeof(t_list);

        return data_size;
    };
    // ----------------------------------------------------------------------------------------------------
    void list::set_data_size(long data_size)
    {
        c_record_size = data_size + sizeof(t_list);

        ( (reeltm_simple::list::t_list_header *)cp_start)->record_size = c_record_size;
    };
    // ----------------------------------------------------------------------------------------------------


};
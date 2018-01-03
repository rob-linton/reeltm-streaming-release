//
// Created by rob on 21/12/17.
//

#ifndef REELTM_AGENT_LIST_H
#define REELTM_AGENT_LIST_H

#include "simple_include.h"

namespace reeltm_simple {

    class list {

    public:

        // type for storage of a pool:recno
        struct t_pool_recno {
            long						pool_recno;
            long						recno;
        };

        // type basic record with locks and varchar key
        // *** do not move the first column (number) ***
        struct t_list {
            long						number;			// this is used as a number lookup if desired
            long							lock_time;
            reeltm_core::t_mime_type		mime_type;
            reeltm_core::t_flag				flag;
            reeltm_core::t_flag				lock_flag;
            unsigned short int			pool_no;
            char						name[0];		// this is the placeholder for the variable key name
        };

        // type basic record with no locks
        struct t_list_nolocks {
            long					number;			// this is used as a number lookup if desired
            reeltm_core::t_mime_type	mime_type;
            reeltm_core::t_flag			flag;
            char					name[0];		// this is the placeholder for the variable key name
        };

        // this is a type "H" header record.
        struct t_list_header {
            //reeltm_core::shared_memory::t_shmem_header	shmem_header;  // <- the first long of any shmem segment is the size of the segment in a long
            char					list_name[5];
            long					list_size;
            long					record_size;
            long					max_records;
            long					freelist_records;
            long					high_water_mark;
            long					delete_list;
            long					delete_count;
            long					rollback1;
            long					rollback2;
            long					rollback3;
            long					rollback4;
            reeltm_core::lock::t_mutex	mutex;
            reeltm_core::t_flag			flag;
        };


        // this is a type "F" freelist record.
        struct t_list_freelist {
            //reeltm_core::t_flag			flag;
            reeltm_core::lock::t_mutex	mutex;
            //long					f1;  // placeholder for the first freelist record
        };


        // constructor
        list();

        // destructor
        ~list();

        // calculate the memory required to set up this list
        long calc_memory_required(long record_size, long max_records, long freelist_records);

        // set up the list
        // when we attach to a list we need to know the start, how big each record actually is and the maximum number of records.
        int create_list(void *p_start, long record_size, long max_records, long freelist_records);

        // when we attach a list we dont need to know anything as it stored in the header record
        void attach_list(void *p_start);

        // destroy the list
        // this should also destroy the shmem object
        void destroy_list();

        // add an element to the list
        void *addrec();
        void *addrec(const reeltm_core::t_mime_type mime_type);

        // after adding a record we commit it
        void commit_rec(void *p_key, const char p_flag[2]);

        // find a record in the list
        // We know how to search for a record because we have a guarenteed t_name field
        // we assume that this field is unique and that we only return the first one we find
        // this ignores those records tht are deleted
        // returns a pointer to the location of this record
        // returns a null if it cant find it
        void *findrec(const reeltm_core::t_flag findflag, char *findstring);
        void *findrec(const reeltm_core::t_flag findflag, char *findstring, void *p_start, long offset);
        void *findrec(const reeltm_core::t_flag findflag, long findnumber);
        void *findrec(const reeltm_core::t_flag findflag, long findnumber, void *p_start, long offset);

        void *findrec(const reeltm_core::t_flag findflag, long findnumber, const char *findfunction, void *p_start, long offset);

        //void *findrec(reeltm_core::t_flag findflag, long findnumberlow, long findnumberhigh);
        void *findrec(long recno);
        long findrec(void *p_rec);


        // deletes an element from the list
        // because the flag that designates the deletion of a record will vary unless we force it
        // we mandate that the first char is the delete flag.
        // because it is possible to delete elements that are already deleted
        int delrec(void *p_rec);

        // update a record
        // all this essentially does is overwrite the data at a specified location
        void updaterec(void *p_data,  void *p_rec);

        // lock a record
        // this makes sure that no one else can get access to this record while we are working with it
        // if the record is locked and we have said we dont want to wait, then return the pid of the locking process
        // else return 0 if the lock succeeded
        int lock(void *p_rec, bool wait, bool init);

        // unlock the record
        // if the record is locked by someone else then return the pid of the locking process
        // else return 0 if successfully unlocked
        // if already unlocked then exit silently and return 0
        int unlock(void *p_rec);

        // this function disables/enables the lock functionality
        // default is to enable 
        void allow_locks(bool flag);

        // this function disables/enables the search functionality on strings and numbers
        // default is to enable
        void allow_find(bool flag);

        // helper function to init a record (including it's mutex)			
        //void init_basic_record(t_list_basic *p_list, reeltm_core::t_flag p_flag);
        //void init_basic_lock_record(t_list_basic_lock *p_list, reeltm_core::t_flag p_flag, reeltm_core::lock *o_lock);
        //void init_simple_record(t_list_simple *p_list, reeltm_core::t_flag p_flag);
        void init_record(t_list *p_list, const reeltm_core::t_flag p_flag, const reeltm_core::t_flag lock_flag, reeltm_core::lock *o_lock, bool setlock, char *name, long number, unsigned short int pool_no);
        void init_header_record(t_list_header *p_list, const reeltm_core::t_flag p_flag, reeltm_core::lock *o_lock, long max_records, long record_size, long freelist_records, long list_size);
        void init_freelist_record(t_list_freelist *p_list, reeltm_core::lock *o_lock);

        // set the flag
        void set_flag(void *p_list, reeltm_core::t_flag p_flag);
        void get_flag(void *p_list, reeltm_core::t_flag p_flag);

        void get_lock_flag(void *p_list, reeltm_core::t_flag p_lock_flag);


        // get the size of the name, we need ot be able to supply this
        //long get_name_size();

        // get the maximum number of records inthis list
        long get_max_records();

        // get the number of freelist records
        long get_freelist_records();

        // get the number of free records
        long get_free_records();

        // ************************************************************************
        // DEGUG
        // work out the number of freelist records that we can fit
        //long get_freelist_record_count();

        // ************************************************************************

        // get the size of the data record
        long get_data_size();

        // set the size of the data record
        void set_data_size(long data_size);

        // get the high water mark from shmem directly
        long c_high_water_mark();

        // set the shared memory size
        void set_list_size(long size);
        long get_list_size();
        void *get_list_start();

        // extend list
        long extend_list(long extend_size);

        // list header
        t_list_header *cp_list_header;


    private:

        // internal lock
        int internal_lock(void *p_rec, bool wait, bool init);

        // internal unlock
        int internal_unlock(void *p_rec);

        // internal rolling lock
        int internal_rolling_lock(void *p_rec, bool init, bool break_stale_lock);

        // internal rolling unlock
        int internal_rolling_unlock(void *p_rec);

        // get lock record
        long get_rolling_lock(long recno, long max_records, long freelist_records);

        // get a poiter to a rolling lock record
        void *findrec_lock(long lock_recno);

        // get and set the lock flag
        void set_lock_flag(void *p_list, const reeltm_core::t_flag p_lock_flag);


        // push a record onto the linked list using safe rollback
        void safe_push_linked_list(const long recno);

        // pop a record off the linked list using safe rollback
        long safe_pop_linked_list();

        // insert a freelist record
        // if we can't insert the freelist record then
        // we just leave it 
        //int insert_freelist_record(void *p_rec);

        // find an actual freelist record, calls get_freelist_record_ptr below
        //void *get_freelist_record();

        // move the high water mark
        //int move_high_water_mark();

        // get the next recno from the hwm
        long get_recno_from_hwm();

        // move the high water mark (new version)
        void check_high_water_mark(long recno);

        // calculate the start of the freelist
        void *calc_start_freelist();

        // calculate the start of the data
        void *calc_start_data();

        // calculate the size of each freelist record
        long calc_freelist_record_size();

        // create a lock helper class
        reeltm_core::lock *co_lock;

        // create a shmem helper class
        reeltm_core::shared_memory *co_shmem;

        // check to see if the variables below are all set
        bool init_ok();

        // find a record ptr using the freelist
        //void *get_freelist_record_ptr();

        // find the first empty record
        // returns null if it couldn't find one, else it returns a pointer
        // to the first empty slot it finds
        void *find_first_empty_rec();

        // the pointer to the start location of the list
        void *cp_start;

        // the pointer to the start of the freelist area
        void *cp_start_freelist;

        // the pointer to the start of the data area
        void *cp_start_data;

        // the size of each record
        long c_record_size;

        // the size of eac freelist record
        long c_freelist_record_size;

        // the size of the variable name record
        // auto calculated when the list is created
        //long c_name_size;

        // the maximum number of records in the list
        long c_max_records;

        // the number of freelist records in the list
        long c_freelist_records;

        // freelist record count
        //long c_get_freelist_record_count;

        // allow locks flag
        bool c_allow_locks;

        // allow find flag
        bool c_allow_find;

        // list ok
        bool c_list_ok;
        
    };

};

#endif //REELTM_AGENT_LIST_H

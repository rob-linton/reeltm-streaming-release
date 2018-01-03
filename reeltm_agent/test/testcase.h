//
// Created by rob on 27/12/17.
//

#ifndef REELTM_AGENT_TESTCASE_H
#define REELTM_AGENT_TESTCASE_H

#include "test_include.h"

namespace reeltm_test {

	class testcase {

	public:
		testcase();
		~testcase();


		int test_locks(std::vector<std::string>& tokens, reeltm_core::misc *co_misc);
		int test_sharedlocks(std::vector<std::string>& tokens, reeltm_core::misc *co_misc);
		int test_sharedmemory(std::vector<std::string>& tokens, reeltm_core::misc *co_misc);
		int test_list(std::vector<std::string>& tokens, reeltm_core::misc *co_misc);
		int test_storage(std::vector<std::string>& tokens, reeltm_core::misc *co_misc);
		int test_storagepool(std::vector<std::string>& tokens, reeltm_core::misc *co_misc);
		int test_table(std::vector<std::string>& tokens, reeltm_core::misc *co_misc);
		int test_machine(std::vector<std::string>& tokens, reeltm_core::misc *co_misc);
		
		//int static test_sharedmemory(std::vector<std::string>& tokens, reeltm_core::misc *co_misc);
		//int static test_list(std::vector<std::string>& tokens, reeltm_core::misc *co_misc);
		//int static test_storage(std::vector<std::string>& tokens, reeltm_core::misc *co_misc);

	};
}


#endif //REELTM_AGENT_TESTCASE_H

cmake_minimum_required(VERSION 3.16)
project(ton-http-api-cpp CXX)

set(API_VERSION_TAG "2.1" CACHE STRING "API Version tag")
message("-- API version tag ${API_VERSION_TAG}")

userver_setup_environment()

# userver custom types
set(USERVER_TYPES_SOURCE
        src/userver/chaotic/io/ton_http/types/ton_hash_hex.cpp
        src/userver/chaotic/io/ton_http/types/ton_hash.cpp
        src/userver/chaotic/io/ton_http/types/ton_addr.cpp
        src/userver/chaotic/io/ton_http/types/ton_addr_without_workchain.cpp
        src/userver/chaotic/io/ton_http/types/int256.cpp
        src/userver/chaotic/io/ton_http/types/bytes.cpp
        src/userver/chaotic/io/std/int64_t.cpp
        src/userver/chaotic/io/std/uint64_t.cpp
        src/userver/chaotic/io/std/int32_t.cpp
        src/userver/chaotic/io/std/uint32_t.cpp
        src/userver/chaotic/io/bool.cpp)
add_library(${PROJECT_NAME}-userver-types STATIC ${USERVER_TYPES_SOURCE})
target_link_libraries(${PROJECT_NAME}-userver-types
        tdutils ton_crypto ton_block userver::core userver::chaotic)
target_include_directories(${PROJECT_NAME}-userver-types PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/..
        ${CMAKE_CURRENT_SOURCE_DIR}/../external/ton
        ${CMAKE_CURRENT_SOURCE_DIR}/../external/userver)

# tokens tlb schemas
set(TLB_TOKENS
        ${CMAKE_CURRENT_SOURCE_DIR}/src/core/tlb/tokens-tlb.cpp
)
add_custom_command(
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/src/core/tlb/
        COMMAND tlbc -o tokens-tlb -n tokens::gen -z ${CMAKE_CURRENT_SOURCE_DIR}/tlb/tokens.tlb
        COMMENT "Generate tokes tlb source files"
        OUTPUT ${TLB_TOKENS}
        DEPENDS tlbc ${CMAKE_CURRENT_SOURCE_DIR}/tlb/tokens.tlb
)
add_custom_target(${PROJECT_NAME}-tlbgen DEPENDS ${TLB_TOKENS})

# openapi schemas
set(OPENAPI_YAML
        ${CMAKE_CURRENT_SOURCE_DIR}/schemas/v2.yaml
)
set(OPENAPI_JSON
        ${CMAKE_CURRENT_SOURCE_DIR}/static/openapi.json
)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_custom_command(
        OUTPUT "${OPENAPI_JSON}"
        COMMAND "${Python3_EXECUTABLE}" -c
        "import sys, json; import yaml; data = yaml.safe_load(open(sys.argv[1],'r',encoding='utf-8')); data['info']['version'] = sys.argv[3]; json.dump(data, open(sys.argv[2],'w',encoding='utf-8'), indent=2, ensure_ascii=False)"
        "${OPENAPI_YAML}" "${OPENAPI_JSON}" "${API_VERSION_TAG}"
        DEPENDS "${OPENAPI_YAML}"
        VERBATIM
)
add_custom_target(${PROJECT_NAME}-openapi-gen DEPENDS ${OPENAPI_JSON})

# chaotic codegen
file(GLOB_RECURSE
        API_SCHEMAS
        ${CMAKE_CURRENT_SOURCE_DIR}/schemas/v2.yaml
)
userver_target_generate_chaotic(
        ${PROJECT_NAME}-chgen
        GENERATE_SERIALIZERS
        LAYOUT "/components/schemas/([^/]*)/=ton_http::schemas::v2::{0}"
        OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src/
        SCHEMAS ${API_SCHEMAS}
        LINK_TARGETS ${PROJECT_NAME}-userver-types
        INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR}/../external/ton
        RELATIVE_TO ${CMAKE_CURRENT_SOURCE_DIR}/
        NO_SAX_PARSE YES
)


# ton-http-api
set(TON_HTTP_API_CPP_SOURCE
        src/main.cpp
        src/components/TonlibComponent.cpp
        src/schemas/v2.cpp
        src/utils/common.cpp
        src/handlers/JsonRpcHandler.cpp
        src/handlers/TonlibHandlerBase.cpp
        src/handlers/blocks/GetMasterchainInfoHandler.cpp
        src/handlers/blocks/GetMasterchainInfoExtHandler.cpp
        src/handlers/utils/DetectAddressHandler.cpp
        src/handlers/utils/DetectHashHandler.cpp
        src/handlers/utils/PackAddressHandler.cpp
        src/handlers/utils/UnpackAddressHandler.cpp
        src/handlers/accounts/GetAddressInformationHandler.cpp
        src/handlers/accounts/GetExtendedAddressInformationHandler.cpp
        src/handlers/accounts/GetWalletInformationHandler.cpp
        src/handlers/accounts/GetAddressBalanceHandler.cpp
        src/handlers/accounts/GetAddressStateHandler.cpp
        src/handlers/blocks/GetMasterchainBlockSignaturesHandler.cpp
        src/handlers/accounts/GetTokenDataHandler.cpp
        src/core/tonlib_worker.cpp
        src/core/tlb/tokens-tlb.cpp
        src/core/tonlib_worker_utils.cpp
        src/core/tonlib_worker_accounts.cpp
        src/core/tonlib_worker_blocks.cpp
        src/core/tonlib_worker_config.cpp
        src/core/tonlib_worker_transactions.cpp
        src/core/tonlib_worker_send.cpp
        src/core/tonlib_worker_tokens.cpp
        src/core/tonlib_worker_dns.cpp
        src/core/dns.cpp
        src/handlers/blocks/GetShardBlockProofHandler.cpp
        src/handlers/blocks/GetConsensusBlockHandler.cpp
        src/handlers/blocks/LookupBlockHandler.cpp
        src/handlers/blocks/GetShardsHandler.cpp
        src/handlers/blocks/GetBlockHandler.cpp
        src/handlers/blocks/GetBlockHeaderHandler.cpp
        src/handlers/blocks/GetOutMsgQueueSizeHandler.cpp
        src/handlers/transactions/GetBlockTransactionsHandler.cpp
        src/handlers/transactions/GetBlockTransactionsExtHandler.cpp
        src/handlers/transactions/GetTransactionsStdHandler.cpp
        src/handlers/transactions/GetTransactionsHandler.cpp
        src/handlers/transactions/TryLocateResultTxHandler.cpp
        src/handlers/transactions/TryLocateSourceTxHandler.cpp
        src/handlers/config/GetConfigParamHandler.cpp
        src/handlers/config/GetConfigAllHandler.cpp
        src/handlers/config/GetLibrariesHandler.cpp
        src/handlers/send/SendBocHandler.cpp
        src/handlers/runmethod/RunGetMethodStdHandler.cpp
        src/handlers/send/EstimateFeeHandler.cpp
        src/handlers/runmethod/RunGetMethodHandler.cpp
        src/handlers/accounts/GetShardAccountCellHandler.cpp
        src/middleware/VersionHeaderMiddleware.cpp
        src/handlers/accounts/DnsResolveHandler.cpp
        src/handlers/accounts/DnsResolveHandler.h
        src/middleware/DebugRequestMiddleware.h
        src/middleware/DebugRequestMiddleware.cpp
)
add_executable(${PROJECT_NAME} ${TON_HTTP_API_CPP_SOURCE})
configure_file(src/version.h.in ${CMAKE_CURRENT_BINARY_DIR}/version.h @ONLY)
target_include_directories(${PROJECT_NAME}
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../external/userver
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../external/ton
        PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/
)

target_compile_options(${PROJECT_NAME} PRIVATE -Wno-c++11-narrowing)
add_dependencies(${PROJECT_NAME} ${PROJECT_NAME}-tlbgen ${PROJECT_NAME}-chgen ${PROJECT_NAME}-openapi-gen)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_20)
target_link_libraries(${PROJECT_NAME} userver::core userver::chaotic tonlib::multiclient-static ${PROJECT_NAME}-userver-types)
target_link_options(${PROJECT_NAME} PUBLIC -rdynamic)

install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)

# Standalone regression tests; build explicitly with --target ton-http-api-cache-test.
add_executable(ton-http-api-cache-test EXCLUDE_FROM_ALL
        tests/request_cache_test.cpp
        src/schemas/v2.cpp)
target_include_directories(ton-http-api-cache-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(ton-http-api-cache-test PRIVATE
        userver::core userver::chaotic ${PROJECT_NAME}-userver-types)
add_dependencies(ton-http-api-cache-test ${PROJECT_NAME}-chgen)

# Deterministic DNS protocol tests; no live lite server or userver testsuite needed.
add_executable(ton-http-api-dns-tests EXCLUDE_FROM_ALL tests/dns_test.cpp src/core/dns.cpp)
target_include_directories(ton-http-api-dns-tests PRIVATE src)
target_link_libraries(ton-http-api-dns-tests PRIVATE smc-envelope ton_block tl_tonlib_api tdutils)
add_test(NAME ton-http-api-dns COMMAND ton-http-api-dns-tests)

# Controlled HTTP/logging tests; no running service, TON node, or userver testsuite.
add_executable(ton-http-api-debug-request-service EXCLUDE_FROM_ALL
        tests/debug_request_service.cpp
        src/middleware/DebugRequestMiddleware.cpp
        src/handlers/JsonRpcHandler.cpp)
target_include_directories(ton-http-api-debug-request-service PRIVATE
        src ${CMAKE_CURRENT_SOURCE_DIR}/.. ${CMAKE_CURRENT_SOURCE_DIR}/../external/ton)
target_link_libraries(ton-http-api-debug-request-service PRIVATE
        userver::core userver::chaotic ${PROJECT_NAME}-chgen ${PROJECT_NAME}-userver-types)
add_test(NAME ton-http-api-debug-request
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/debug_request_tests.py
        $<TARGET_FILE:ton-http-api-debug-request-service>)

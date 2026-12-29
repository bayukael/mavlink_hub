cmake_minimum_required(VERSION 3.13)
project(pendarlab_app_mavlink_hub VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_BUILD_RPATH_USE_ORIGIN TRUE)
set(NAMESPACE pendarlab)
set(PACKAGE_FILENAME mavlink_hub)
set(PACKAGE_NAME PendarlabMavlinkHub)
set(MAVLINK_HEADER_DIR "" CACHE PATH "Path to mavlink header directory")

find_package(GTest CONFIG REQUIRED)
find_package(PendarlabMavlinkHubSdk 1.0.0 REQUIRED)
find_package(PendarlabMavlinkEndpoint 1.0.0 REQUIRED)
find_package(Threads REQUIRED)

##############################################################################
###########################     AgentRegistry     ############################
##############################################################################
add_library(MavlinkHubAgentRegistry SHARED
  src/agent_registry/AgentRegistry.cpp
  src/agent_registry/AgentRegistryUser.cpp
)
target_include_directories(MavlinkHubAgentRegistry PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubAgentRegistry
    PUBLIC pendarlab::MavlinkHubSdk
)
set_target_properties(MavlinkHubAgentRegistry PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_agent_registry)

##############################################################################
##############################     Manager     ###############################
##############################################################################
add_library(MavlinkHubManager SHARED
  src/manager/Manager.cpp
  src/manager/ManagerResourceRequester.cpp
  src/manager/mavlink_endpoint_user/MavlinkEndpointUser.cpp
)
target_include_directories(MavlinkHubManager PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubManager
    PUBLIC pendarlab::MavlinkHubSdk
    PUBLIC pendarlab::MavlinkEndpoint
    PUBLIC MavlinkHubAgentRegistry
)
set_target_properties(MavlinkHubManager PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_manager)

# ##############################################################################
# ########################     MavlinkEndpointUser     #########################
# ##############################################################################
# add_library(MavlinkHubEndpointUser SHARED
#   src/mavlink_endpoint_user/MavlinkEndpointUser.cpp
# )
# target_include_directories(MavlinkHubEndpointUser PUBLIC 
#     $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
#     $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
#     $<INSTALL_INTERFACE:include>
# )
# target_link_libraries(MavlinkHubEndpointUser
#     PUBLIC MavlinkHubManager
# )
# set_target_properties(MavlinkHubEndpointUser PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_endpoint_user)

##############################################################################
#########################     ShutdownController     #########################
##############################################################################
add_library(MavlinkHubShutdownController SHARED
  src/app/shutdown_controller/ShutdownController.cpp
)
target_include_directories(MavlinkHubShutdownController PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubShutdownController
    PUBLIC pendarlab::MavlinkHubSdk
)
set_target_properties(MavlinkHubShutdownController PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_shutdown_controller)

##############################################################################
########################     SignalHandler     ###############################
##############################################################################
add_library(MavlinkHubSignalHandler SHARED
  src/app/signal_handler/SignalHandler.cpp
)
target_include_directories(MavlinkHubSignalHandler PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubSignalHandler
    PUBLIC MavlinkHubShutdownController
    PUBLIC Threads::Threads
)
set_target_properties(MavlinkHubSignalHandler PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_signal_handler)

##############################################################################
########################     SignalHandler Test     ##########################
##############################################################################
add_executable(MavlinkHubSignalHandlerTest
  test/app/signal_handler/signal_handler_test.cpp
)
target_include_directories(MavlinkHubSignalHandlerTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubSignalHandlerTest
  PRIVATE gtest
  PRIVATE MavlinkHubSignalHandler
  PRIVATE MavlinkHubShutdownController
  PRIVATE Threads::Threads
)

##############################################################################
########################     ShutdownController Test    #####################
##############################################################################
add_executable(MavlinkHubShutdownControllerTest
  test/app/shutdown_controller/shutdown_controller_test.cpp
)
target_include_directories(MavlinkHubShutdownControllerTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubShutdownControllerTest
  PRIVATE gtest
  PRIVATE MavlinkHubShutdownController
  PRIVATE Threads::Threads
)

##############################################################################
#########################     StartupArgsParser    #########################
##############################################################################
add_library(MavlinkHubStartupArgsParser SHARED
  src/app/startup/ArgsParser.cpp
)
target_include_directories(MavlinkHubStartupArgsParser PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/external/cli11-2.7.2/include>
)
target_link_libraries(MavlinkHubStartupArgsParser
    PUBLIC pendarlab::MavlinkHubSdk
    PUBLIC MavlinkHubJsonUtils
)
set_target_properties(MavlinkHubStartupArgsParser PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_startup_args_parser)

##############################################################################
########################     StartupAppConfigurator    #######################
##############################################################################
add_library(MavlinkHubStartupAppConfigurator SHARED
  src/app/startup/AppConfigurator.cpp
)
target_include_directories(MavlinkHubStartupAppConfigurator PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubStartupAppConfigurator
    PUBLIC MavlinkHubJsonUtils
    PUBLIC pendarlab::MavlinkHubSdk
)
set_target_properties(MavlinkHubStartupAppConfigurator PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_startup_app_configurator)

##############################################################################
##########################     CliUiController     ###########################
##############################################################################
add_library(MavlinkHubCliUiController SHARED
  src/app/ui_handler/CliCommandDescriptor.cpp
  src/app/ui_handler/CliUiController.cpp
)
target_include_directories(MavlinkHubCliUiController PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubCliUiController
    PUBLIC pendarlab::MavlinkHubSdk
    PUBLIC MavlinkHubAppService
    PUBLIC MavlinkHubJsonUtils
    PUBLIC Threads::Threads
)
set_target_properties(MavlinkHubCliUiController PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_cli_ui_controller)

##############################################################################
##########################     CliRoutine     ############################
##############################################################################
add_library(MavlinkHubCliRoutine SHARED
  src/app/ui_handler/CliRoutine.cpp
)
target_include_directories(MavlinkHubCliRoutine PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubCliRoutine
    PUBLIC MavlinkHubShutdownController
)
set_target_properties(MavlinkHubCliRoutine PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_cli_routine)

##############################################################################
############################     CliUiHandler     ############################
##############################################################################
add_library(MavlinkHubCliUiHandler SHARED
  src/app/ui_handler/CliUiHandler.cpp
  external/ftxui-7.0.3/ftxui.cpp
)
target_include_directories(MavlinkHubCliUiHandler PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/external/ftxui-7.0.3>
)
target_link_libraries(MavlinkHubCliUiHandler
    PUBLIC pendarlab::MavlinkHubSdk
    PUBLIC MavlinkHubCliUiController
    PUBLIC MavlinkHubCliRoutine
    PUBLIC Threads::Threads
)
set_target_properties(MavlinkHubCliUiHandler PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_cli_ui_handler)

##############################################################################
#########################     CliUiPreview     ################################
##############################################################################
add_executable(MavlinkHubCliUiPreview
  test/app/ui_handler/CliUiPreview.cpp
)
target_include_directories(MavlinkHubCliUiPreview PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/test>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/external/ftxui-7.0.3>
)
target_link_libraries(MavlinkHubCliUiPreview
  PRIVATE MavlinkHubCliUiHandler
  PRIVATE MavlinkHubMockAppService
  PRIVATE Threads::Threads
)

##############################################################################
########################     CliUiController Test     ########################
##############################################################################
add_executable(MavlinkHubCliUiControllerTest
  test/app/ui_handler/cli_ui_controller_test.cpp
)
target_include_directories(MavlinkHubCliUiControllerTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/test>
)
target_link_libraries(MavlinkHubCliUiControllerTest
  PRIVATE gtest
  PRIVATE MavlinkHubCliUiController
  PRIVATE MavlinkHubMockAppService
)

##############################################################################
#####################     CliCommandDescriptor Test     ######################
##############################################################################
add_executable(MavlinkHubCliCommandDescriptorTest
  test/app/ui_handler/cli_command_descriptor_test.cpp
  src/app/ui_handler/CliCommandDescriptor.cpp
)
target_include_directories(MavlinkHubCliCommandDescriptorTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubCliCommandDescriptorTest
  PRIVATE gtest
)

##############################################################################
################   CliUiController Startup-Plan Test   #######################
##############################################################################
add_executable(MavlinkHubCliUiControllerPlanTest
  test/app/ui_handler/cli_ui_controller_plan_test.cpp
)
target_include_directories(MavlinkHubCliUiControllerPlanTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/test>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/external/jsoncons-1.9.0/include>
)
target_compile_options(MavlinkHubCliUiControllerPlanTest
  PRIVATE -Wno-address-of-packed-member
)
target_link_libraries(MavlinkHubCliUiControllerPlanTest
  PRIVATE gtest
  PRIVATE pendarlab::ByteTransport
  PRIVATE pendarlab::MavlinkHubSdk
  PRIVATE MavlinkHubManager
  PRIVATE MavlinkHubAppService
  PRIVATE MavlinkHubCliUiController
  PRIVATE MavlinkHubStartupAppConfigurator
  PRIVATE MavlinkHubMockAgent
  PRIVATE MavlinkHubMockByteTransport
  PRIVATE MavlinkHubMockLibLoader
)
target_compile_definitions(MavlinkHubCliUiControllerPlanTest
  PRIVATE TEST_PLAN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/test/app/ui_handler/"
)

##############################################################################
########################     CliRoutine Test     #############################
##############################################################################
add_executable(MavlinkHubCliRoutineTest
  test/app/ui_handler/cli_routine_test.cpp
)
target_include_directories(MavlinkHubCliRoutineTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/test>
)
target_link_libraries(MavlinkHubCliRoutineTest
  PRIVATE gtest
  PRIVATE MavlinkHubCliRoutine
  PRIVATE MavlinkHubShutdownController
)

##############################################################################
##############################     LibLoader     #############################
##############################################################################
add_library(MavlinkHubLibLoader SHARED
  src/app/lib_loader/LibLoader.cpp
)
target_include_directories(MavlinkHubLibLoader PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubLibLoader
    PUBLIC pendarlab::MavlinkHubSdk
)
set_target_properties(MavlinkHubLibLoader PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_lib_loader)

##############################################################################
##############################     JsonUtils     #############################
##############################################################################
add_library(MavlinkHubJsonUtils SHARED
  src/common/json_utils/JsonUtils.cpp
)
target_include_directories(MavlinkHubJsonUtils PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/external/jsoncons-1.9.0/include>
)
target_link_libraries(MavlinkHubJsonUtils
    PUBLIC pendarlab::MavlinkHubSdk
    PUBLIC pendarlab::MavlinkEndpoint
)
set_target_properties(MavlinkHubJsonUtils PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_json_utils)

##############################################################################
#############################     AppService     #############################
##############################################################################
add_library(MavlinkHubAppService SHARED
  src/app/app_service/AppService.cpp
  src/app/app_service/AppServiceCommandDescriptor.cpp
)
target_include_directories(MavlinkHubAppService PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubAppService
  PUBLIC MavlinkHubShutdownController
  PUBLIC MavlinkHubStartupArgsParser
  PUBLIC MavlinkHubLibLoader
  PUBLIC MavlinkHubJsonUtils
  PUBLIC pendarlab::MavlinkHubSdk
)
set_target_properties(MavlinkHubAppService PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_app_service)

##############################################################################
################################     App     #################################
##############################################################################
add_library(MavlinkHubApp SHARED
  src/app/App.cpp
)
target_include_directories(MavlinkHubApp PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubApp
  PUBLIC MavlinkHubManager
  PUBLIC MavlinkHubShutdownController
  PUBLIC MavlinkHubSignalHandler
  PUBLIC MavlinkHubStartupArgsParser
  PUBLIC MavlinkHubStartupAppConfigurator
  PUBLIC MavlinkHubCliUiHandler
  PUBLIC MavlinkHubAppService
  PUBLIC pendarlab::MavlinkHubSdk
)
set_target_properties(MavlinkHubApp PROPERTIES OUTPUT_NAME pendarlab-mavlink_hub_app)

##############################################################################
################################     Main     ################################
##############################################################################
add_executable(mavlink_hub
  src/main.cpp
)
target_include_directories(mavlink_hub PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_compile_options(mavlink_hub
  PRIVATE -Wno-address-of-packed-member
)
target_link_libraries(mavlink_hub
  PRIVATE MavlinkHubApp
)

##############################################################################
#############################     MockAgent    ###############################
##############################################################################
add_library(MavlinkHubMockAgent SHARED
  test/mock_agent/MockAgent.cpp
  test/mock_agent/MockAgentDefinition.cpp
  test/mock_agent/MockFailStartAgent.cpp
  test/mock_agent/MockFailStartAgentDefinition.cpp
)
target_include_directories(MavlinkHubMockAgent PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/test>
)
target_link_libraries(MavlinkHubMockAgent
  PRIVATE pendarlab::MavlinkHubSdk
)

##############################################################################
########################     MockAgent Test    ###############################
##############################################################################
add_executable(MavlinkHubMockAgentTest
  test/mock_agent/mock_agent_test.cpp
)
target_include_directories(MavlinkHubMockAgentTest PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/test>
)
target_link_libraries(MavlinkHubMockAgentTest
  PRIVATE MavlinkHubMockAgent
  PRIVATE pendarlab::MavlinkHubSdk
  PRIVATE gtest
)

##############################################################################
#########################     MockByteTransport    ###########################
##############################################################################
add_library(MavlinkHubMockByteTransport SHARED
  test/mock_byte_transport/MockByteTransport.cpp
  test/mock_byte_transport/MockByteTransportDefinition.cpp
)
target_include_directories(MavlinkHubMockByteTransport PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/test>
)
target_link_libraries(MavlinkHubMockByteTransport
  PRIVATE pendarlab::ByteTransport
)

##############################################################################
########################     MockLibLoader    ################################
##############################################################################
add_library(MavlinkHubMockLibLoader INTERFACE)
target_include_directories(MavlinkHubMockLibLoader INTERFACE 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/test>
)
target_link_libraries(MavlinkHubMockLibLoader
  INTERFACE MavlinkHubLibLoader
)

##############################################################################
########################     MockAppService    ###############################
##############################################################################
add_library(MavlinkHubMockAppService INTERFACE)
target_include_directories(MavlinkHubMockAppService INTERFACE 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/test>
)
target_link_libraries(MavlinkHubMockAppService
  INTERFACE MavlinkHubAppService
)


##############################################################################
#########################     AgentRegistry Test    ##########################
##############################################################################
add_executable(MavlinkHubAgentRegistryTest
  test/agent_registry/agent_registry_test.cpp
)
target_include_directories(MavlinkHubAgentRegistryTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> 
)
target_compile_options(MavlinkHubAgentRegistryTest
  PRIVATE -Wno-address-of-packed-member
)
target_link_libraries(MavlinkHubAgentRegistryTest
  PRIVATE MavlinkHubAgentRegistry
  PRIVATE gtest
)

##############################################################################
############################     Manager Test    #############################
##############################################################################
add_executable(MavlinkHubManagerTest
  test/manager/manager_test.cpp
)
target_include_directories(MavlinkHubManagerTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${MAVLINK_HEADER_DIR}/include>
)
target_compile_options(MavlinkHubManagerTest
  PRIVATE -Wno-address-of-packed-member
)
target_link_libraries(MavlinkHubManagerTest
  PRIVATE pendarlab::ByteTransport
  PRIVATE MavlinkHubManager
  PRIVATE gtest
  PRIVATE pendarlab::MavlinkHubSdk
  PRIVATE MavlinkHubMockAgent
  PRIVATE MavlinkHubMockByteTransport
)

##############################################################################
##########################     Lib Loader Test     ###########################
##############################################################################
add_executable(MavlinkHubLibLoaderTest
  test/app/lib_loader/lib_loader_test.cpp
)
target_include_directories(MavlinkHubLibLoaderTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_compile_options(MavlinkHubLibLoaderTest
  PRIVATE -Wno-address-of-packed-member
)
target_link_libraries(MavlinkHubLibLoaderTest
  PRIVATE gtest
  PRIVATE pendarlab::ByteTransport
  PRIVATE MavlinkHubAgentRegistry
  PRIVATE MavlinkHubLibLoader
)
target_compile_definitions(MavlinkHubLibLoaderTest
  PRIVATE MOCK_BYTE_TRANSPORT_LIB_PATH="$<TARGET_FILE:MavlinkHubMockByteTransport>"
  PRIVATE MOCK_AGENT_LIB_PATH="$<TARGET_FILE:MavlinkHubMockAgent>"
)

##############################################################################
########################     Json Utilities Test     #########################
##############################################################################
add_executable(MavlinkHubJsonUtilsTest
  test/app/common/json_utils/json_utils_test.cpp
)
target_include_directories(MavlinkHubJsonUtilsTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/external/jsoncons-1.9.0/include>
)
target_link_libraries(MavlinkHubJsonUtilsTest
  PRIVATE gtest
  PRIVATE MavlinkHubJsonUtils
)
target_compile_definitions(MavlinkHubJsonUtilsTest
  PRIVATE TEST_PLAN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/test/app/common/json_utils/"
  PRIVATE RESOURCES_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/resources/examples/"
)

##############################################################################
#####################     StartupAppConfigurator Test     ####################
##############################################################################
add_executable(MavlinkHubStartupAppConfiguratorTest
  test/app/startup/app_configurator_test.cpp
)
target_include_directories(MavlinkHubStartupAppConfiguratorTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/external/jsoncons-1.9.0/include>
)
target_link_libraries(MavlinkHubStartupAppConfiguratorTest
  PRIVATE gtest
  PRIVATE MavlinkHubStartupAppConfigurator
  PRIVATE MavlinkHubMockLibLoader
  PRIVATE MavlinkHubMockAppService
)
target_compile_definitions(MavlinkHubStartupAppConfiguratorTest
  PRIVATE TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/test/app/startup/"
)

##############################################################################
#######################     StartupArgsParser Test     #######################
##############################################################################
add_executable(MavlinkHubStartupArgsParserTest
  test/app/startup/args_parser_test.cpp
)
target_include_directories(MavlinkHubStartupArgsParserTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/external/cli11-2.7.2/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/external/jsoncons-1.9.0/include>
)
target_link_libraries(MavlinkHubStartupArgsParserTest
  PRIVATE gtest
  PRIVATE MavlinkHubStartupArgsParser
)
target_compile_definitions(MavlinkHubStartupArgsParserTest
  PRIVATE TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/test/app/startup/"
)

##############################################################################
##########################     App Service Test     ##########################
##############################################################################
add_executable(MavlinkHubAppServiceTest
  test/app/app_service/app_service_test.cpp
)
target_include_directories(MavlinkHubAppServiceTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/test>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/external/jsoncons-1.9.0/include>
)
target_link_libraries(MavlinkHubAppServiceTest
  PRIVATE gtest
  PRIVATE MavlinkHubAppService
  PRIVATE MavlinkHubMockLibLoader
)

##############################################################################
##############################     App Test     ##############################
##############################################################################
add_executable(MavlinkHubAppTest
  test/app/app_test.cpp
)
target_include_directories(MavlinkHubAppTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)

##############################################################################
####################  AppServiceCommandDescriptor Test  ######################
##############################################################################
add_executable(MavlinkHubAppServiceCommandDescriptorTest
  test/app/types/command_descriptor_test.cpp
)
target_include_directories(MavlinkHubAppServiceCommandDescriptorTest PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(MavlinkHubAppServiceCommandDescriptorTest
  PRIVATE gtest
  PRIVATE MavlinkHubAppService
)

##############################################################################
###########################     Install Rules     ############################
##############################################################################
# mavlink_hub installs only what is needed to run the application: the
# executable and its internal shared libraries. Dependency packages
# (mavlink_hub_sdk, mavlink_endpoint, byte_transport) are a build-time
# find_package concern and are deliberately NOT installed here; neither are the
# test executables, the mock plugin libraries, headers, or CMake package
# configs.
#
# The installed tree is relocatable: the executable resolves its internal
# libraries through `$ORIGIN/<libdir>` and the internal libraries resolve each
# other through `$ORIGIN`. `$ORIGIN` is literal in CMake; only `${...}` expands.
# A relative CMAKE_INSTALL_LIBDIR (the GNUInstallDirs default) is assumed.
include(GNUInstallDirs)

set(MAVLINK_HUB_INTERNAL_LIBRARIES
  MavlinkHubAgentRegistry
  MavlinkHubManager
  MavlinkHubShutdownController
  MavlinkHubSignalHandler
  MavlinkHubStartupArgsParser
  MavlinkHubStartupAppConfigurator
  MavlinkHubCliUiController
  MavlinkHubCliRoutine
  MavlinkHubCliUiHandler
  MavlinkHubLibLoader
  MavlinkHubJsonUtils
  MavlinkHubAppService
  MavlinkHubApp
)

foreach(_mavlink_hub_lib IN LISTS MAVLINK_HUB_INTERNAL_LIBRARIES)
  set_target_properties(${_mavlink_hub_lib} PROPERTIES
    INSTALL_RPATH "$ORIGIN"
  )
  install(TARGETS ${_mavlink_hub_lib}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  )
endforeach()

set_target_properties(mavlink_hub PROPERTIES
  INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}"
)
install(TARGETS mavlink_hub
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

##############################################################################
##############################     License     ###############################
##############################################################################

# Clause 2 of BSD-3-Clause requires a binary redistribution to reproduce the
# notice, so the license has to travel with whatever `cmake --install` produces.
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE
    DESTINATION ${CMAKE_INSTALL_DOCDIR}
)

include("${CMAKE_CURRENT_LIST_DIR}/RequireSonarMainBranch.cmake")

# Resolve HEAD at scan time because the checkout can advance after configuration.
execute_process(
  COMMAND "${_SCOPETIMER_GIT_EXECUTABLE}" rev-parse --verify HEAD
  WORKING_DIRECTORY "${SCOPETIMER_SOURCE_DIR}"
  RESULT_VARIABLE result
  OUTPUT_VARIABLE revision
  OUTPUT_STRIP_TRAILING_WHITESPACE
)
string(LENGTH "${revision}" revisionLength)
if(NOT result EQUAL 0 OR NOT revision MATCHES "^[0-9a-f]+$" OR NOT revisionLength EQUAL 40)
  message(FATAL_ERROR "[sonar_scan] ERROR: cannot determine the full Git revision.")
endif()

execute_process(
  COMMAND "${SCOPETIMER_SCANNER}"
          --define "sonar.projectBaseDir=${SCOPETIMER_SOURCE_DIR}"
          --define "sonar.projectVersion=${revision}"
          --define "sonar.cfamily.compile-commands=${SCOPETIMER_COMPILE_COMMANDS}"
          --define "sonar.coverageReportPaths=${SCOPETIMER_COVERAGE_REPORT}"
  WORKING_DIRECTORY "${SCOPETIMER_SOURCE_DIR}"
  RESULT_VARIABLE result
)
if(NOT "${result}" STREQUAL "0")
  message(FATAL_ERROR "[sonar_scan] ERROR: scanner failed (${result}).")
endif()

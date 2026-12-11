file(READ "${CMAKE_CURRENT_LIST_DIR}/pack.json" PACK_JSON)
string(JSON PACK_NAME GET "${PACK_JSON}" name)

foreach(_dep IN ITEMS rigComponent rigProjectComponent)
	if(NOT TARGET ${_dep})
		if(DEFINED RIGKIT_ROOT AND NOT RIGKIT_ROOT STREQUAL "")
			set(_dir "${RIGKIT_ROOT}/packs/${_dep}")
		else()
			set(_dir "${CMAKE_SOURCE_DIR}/packs/${_dep}")
		endif()
		if(EXISTS "${_dir}/CMakeLists.txt")
			add_subdirectory("${_dir}" "${CMAKE_BINARY_DIR}/packs/${_dep}")
		endif()
	endif()
endforeach()

add_library(${PACK_NAME} STATIC
	src/rigPlotComponent.cpp
	src/rigPlotComponent.h
	src/CompositePass.cpp
	src/CCompositePass.h
	src/PathGpuCache.cpp
	src/CPathGpuCache.h
	src/Envelope.h
	src/CBrush.h
	src/CStamp.h
	src/CKnife.h
	src/PlotFormatRegistry.cpp
	src/PlotFormatRegistry.h
	src/PlotPipelineRegistry.cpp
	src/PlotPipelineRegistry.h
	src/PlotStepRegistry.cpp
	src/PlotStepRegistry.h
	src/PlotStepOps.cpp
	src/PlotStepOps.h
	src/CPlotStep.h
	src/PlotStepComponents.h
	src/StampRegistry.cpp
	src/StampRegistry.h
	src/PlotEmitRegistry.cpp
	src/PlotEmitRegistry.h
)
target_link_libraries(${PACK_NAME} PUBLIC rigkit)
foreach(_dep IN ITEMS rigComponent rigProjectComponent)
	if(TARGET ${_dep})
		target_link_libraries(${PACK_NAME} PUBLIC ${_dep})
	endif()
endforeach()
target_include_directories(${PACK_NAME} PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/src>
)
target_compile_definitions(${PACK_NAME} PUBLIC RIGKIT_HAS_RIGPLOTCOMPONENT=1)

message(STATUS "Configured pack: ${PACK_NAME} (plotter data-only)")

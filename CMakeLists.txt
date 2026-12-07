file(READ "${CMAKE_CURRENT_LIST_DIR}/pack.json" PACK_JSON)
string(JSON PACK_NAME GET "${PACK_JSON}" name)

if(NOT TARGET rigComponent)
	if(DEFINED RIGKIT_ROOT AND NOT RIGKIT_ROOT STREQUAL "")
		set(_rigComponent_dir "${RIGKIT_ROOT}/packs/rigComponent")
	else()
		set(_rigComponent_dir "${CMAKE_SOURCE_DIR}/packs/rigComponent")
	endif()
	if(EXISTS "${_rigComponent_dir}/CMakeLists.txt")
		add_subdirectory("${_rigComponent_dir}" "${CMAKE_BINARY_DIR}/packs/rigComponent")
	endif()
endif()

if(NOT TARGET rigProject)
	if(DEFINED RIGKIT_ROOT AND NOT RIGKIT_ROOT STREQUAL "")
		set(_rigProject_dir "${RIGKIT_ROOT}/packs/rigProject")
	else()
		set(_rigProject_dir "${CMAKE_SOURCE_DIR}/packs/rigProject")
	endif()
	if(EXISTS "${_rigProject_dir}/CMakeLists.txt")
		add_subdirectory("${_rigProject_dir}" "${CMAKE_BINARY_DIR}/packs/rigProject")
	endif()
endif()

add_library(${PACK_NAME} STATIC
	src/rigPlotComponent.cpp
	src/rigPlotComponent.h
	src/CompositePass.cpp
	src/CCompositePass.h
	src/PathGpuCache.cpp
	src/CPathGpuCache.h
	src/PlotPathFlatten.cpp
	src/PlotPathFlatten.h
	src/PathFitOps.cpp
	src/PathFitOps.h
	src/PathImportMode.cpp
	src/PlotPathBounds.cpp
	src/PlotPathBounds.h
	src/Envelope.h
	src/BedPresets.cpp
	src/BedPresets.h
	src/Workzone.cpp
	src/Workzone.h
	src/DocPlacement.cpp
	src/DocPlacement.h
	src/CBrush.h
	src/CStamp.h
	src/StampFootprint.cpp
	src/StampFootprint.h
	src/CKnife.h
	src/ToolStampPressure.cpp
	src/ToolStampPressure.h
	src/ToolLeadMotion.cpp
	src/ToolLeadMotion.h
	src/ToolStrokeProfile.cpp
	src/ToolStrokeProfile.h
	src/ToolLagMotion.cpp
	src/ToolLagMotion.h
	src/ToolEmitFingerprint.cpp
	src/ToolEmitFingerprint.h
	src/ToolSettingsIo.cpp
	src/ToolSettingsIo.h
	src/ToolPresets.cpp
	src/ToolPresets.h
	src/StampPresets.cpp
	src/StampPresets.h
	src/FillStyleIo.cpp
	src/FillStyleIo.h
	src/FillPresets.cpp
	src/FillPresets.h
	src/FinderSettingsIo.cpp
	src/FinderSettingsIo.h
	src/FinderPresets.cpp
	src/FinderPresets.h
	src/PlotterPresets.cpp
	src/PlotterPresets.h
	src/PlotSerializers.cpp
	src/PlotSerializers.h
	src/PlotFormatRegistry.cpp
	src/PlotFormatRegistry.h
	src/PlotPipelineRegistry.cpp
	src/PlotPipelineRegistry.h
	src/StampRegistry.cpp
	src/StampRegistry.h
	src/PlotEmitRegistry.cpp
	src/PlotEmitRegistry.h
	src/PlotPathUtil.cpp
	src/PlotPathUtil.h
	src/PreparedBags.cpp
	src/PreparedBags.h
	src/DocRevision.cpp
	src/DocRevision.h
	src/EnttMingwForce.cpp
)
target_link_libraries(${PACK_NAME} PUBLIC rigkit)
if(TARGET rigComponent)
	target_link_libraries(${PACK_NAME} PUBLIC rigComponent)
endif()
if(TARGET rigProject)
	target_link_libraries(${PACK_NAME} PUBLIC rigProject)
endif()
target_include_directories(${PACK_NAME} PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/src>
)

if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/tools/paths_smoke.cpp")
	add_executable(paths_smoke "${CMAKE_CURRENT_LIST_DIR}/tools/paths_smoke.cpp")
	target_link_libraries(paths_smoke PRIVATE ${PACK_NAME})
endif()

message(STATUS "Configured pack: ${PACK_NAME} (plotter data-only)")


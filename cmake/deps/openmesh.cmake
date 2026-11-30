if (NOT TARGET OpenMeshCore)
   message(STATUS "Fetching OpenMesh")
   FetchContent_Declare(openmesh
       GIT_REPOSITORY https://www.graphics.rwth-aachen.de:9000/OpenMesh/OpenMesh
       GIT_TAG ded6081c3eea2fea42970fb104ccc3bb824c0add # October 2026
       SOURCE_DIR "${AXOPLOTL_EXTERNAL_DIR}/OpenMesh"
       )
   FetchContent_MakeAvailable(openmesh)
   target_compile_features(OpenMeshCore PRIVATE cxx_std_20)
endif()

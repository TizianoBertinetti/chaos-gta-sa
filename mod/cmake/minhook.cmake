include(FetchContent)
FetchContent_Declare(LIB_MINHOOK
	GIT_REPOSITORY https://github.com/TsudaKageyu/minhook
	GIT_TAG c3fcafdc10146beb5919319d0683e44e3c30d537) # v1.3.4

message("Fetching MinHook from GitHub...")
FetchContent_MakeAvailable(LIB_MINHOOK)

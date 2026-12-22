include(FetchContent)
FetchContent_Declare(EFSW
	GIT_REPOSITORY https://github.com/SpartanJ/efsw
	GIT_TAG 62f785c56b7a34f035193d4cb831921347b586b8) # 1.4.1

message("Fetching efsw from GitHub...")
FetchContent_MakeAvailable(EFSW)
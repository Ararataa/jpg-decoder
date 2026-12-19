add_executable(main)

set_property(TARGET main PROPERTY CXX_STANDARD 17)
target_sources(main
	PRIVATE
	main.cpp decoder.cpp bitReader.cpp
)
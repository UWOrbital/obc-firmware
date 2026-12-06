rm compile_commands.json >& /dev/null # We will regen this later
mkdir -p build_arm && cd build_arm
cmake .. -DCMAKE_BUILD_TYPE=Examples -DEXAMPLE_TYPE=CC1120_TEMP -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DBOARD_TYPE=OBC_REVISION_1
cmake --build .
cd ..
ln -s $(pwd)/build_arm/compile_commands.json $(pwd)/compile_commands.json

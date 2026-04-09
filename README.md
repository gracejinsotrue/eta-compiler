This repository contains the source code for our CS 4120 compiler project.

## Structure
The project is split up as such:
- `src/`: contains all of the source code we've written for the project
- `tests/`: contains unit tests for testing the project
- `vendor/`: contains code for 3rd party packages used in the project

The project is built with CMake.

## Run Instructions
#### To run this image on something that isn't an M1+:
1. Install docker
2. Start the docker daemon
3. `docker build -t custom-compiler-v2 .`
4. `docker run -it --name compiler-v2 -v "$PWD:/home/student/shared" custom-compiler-v2`
    1.  If the docker container is already running, execute this command instead to get inside the container: `docker exec -it compiler-v2 /bin/bash`

#### To run this on Apple Silicon:
1. Install docker (`brew install --cask docker`)
2. Start docker using `docker ps`
3. `docker build --platform linux/amd64 -t custom-compiler-v2 .`
4. `docker run -it --platform linux/amd64 --name compiler-v2 -v "$PWD:/home/student/shared" custom-compiler-v2`
    1. If the docker container is already running, execute this command instead to get inside the container: `docker exec -it compiler-v2 /bin/bash`


### Executing Eta Compiler:
1. Go the the project directory (`/home/student/shared`)
2. Execute the following commands:
`cmake -B build`
`cmake --build build`
3. Change the execution permission for scripts
`chmod +x ./etac-build`
`chmod +x ./run-eth-tests`
4. For example, to run lexer on .eta files, execute the following
`./build/etac --lex <source_files>`
This generates output files `.lexed` with the same name as input files, under the root directory.
To specify an output directory, supply `-D <path>` command, where path is relative to the root.
If unspecified, the default path is the root directory.
`./build/etac -D <path> --lex <source_files>`

## Tests
### Executing Test Harness
1. Inside Docker, go to the the eth directory (/home/student/eth)
2. To run the eth pa4 tests and our custom pa4-tests, execute the following commands
-  ` eth -compilerpath ../shared -testpath ./tests/pa4 ./tests/pa4/ethScript `
-  ` eth -compilerpath ../shared -testpath ../shared/tests/pa4-custom ../shared/tests/pa4-custom/ethScript `
3. (Optional) To run all Eth Test Harness tests AND custom tests at once, execute this command:
- `../shared/run-eth-tests`
- Any ethScripts that failed at least one test will be reported at the end of the output.
4. (Optional) How to run individual tests:
    - `eth -compilerpath ../shared -testpath ./tests/pa1 ./tests/pa1/ethScript`
    - `eth -compilerpath ../shared -testpath ./tests/pa2 ./tests/pa2/ethScript`
    - `eth -compilerpath ../shared -testpath ./tests/pa3 ./tests/pa3/ethScript`
    - `eth -compilerpath ../shared -testpath ./tests/pa4 ./tests/pa4/ethScript`
    - `eth -compilerpath ../shared -testpath ../shared/tests/pa2_ta ../shared/tests/pa2_ta/ethScript`
    - `eth -compilerpath ../shared -testpath ../shared/tests/pa3-custom ../shared/tests/pa3-custom/ethScript`
    - `eth -compilerpath ../shared -testpath ../shared/tests/pa4-custom ../shared/tests/pa4-custom/ethScript`
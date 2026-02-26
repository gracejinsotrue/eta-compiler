This repository contains the source code for our CS 4120 compiler project.

## Structure
The project is split up as such:
- `src/`: contains all of the source code we've written for the project
- `tests/`: contains unit tests for testing the project
- `vendor/`: contains code for 3rd party packages used in the project

The project is built with CMake.

## Run Instructions
#### To run this image on something that isn't an M1+:
1. install docker
2. start the docker daemon
3. `docker build -t custom-compiler .`
4. `docker run -it --name compiler-test -v "$PWD:/home/student/shared" custom-compiler`
4b. If the docker container is already running, execute this command instead to get inside the container
`docker exec -it compiler-test /bin/bash`

#### To run this on Apple Silicon:
1. install docker (brew install --cask docker)
2. start docker using `docker ps`
3. `docker build --platform linux/amd64 -t custom-compiler .`
4. `docker run -it --platform linux/amd64 --name compiler-test -v "$PWD:/home/student/shared" custom-compiler`
4b. If the docker container is already running, execute this command instead to get inside the container
`docker exec -it compiler-test /bin/bash`


### Executing Eta Compiler:
1. Go the the project directory (/home/student/shared)
2. Execute the following commands:
`cmake -B build`
`cmake --build build`
3. Change the execution permission for scripts
`chmod +x ./etac-build`
`chmod +x ./run-tests`
4. To run lexer on .eta files, execute the following
`./build/etac --lex <source_files>`
This generates output files .lexed with the same name as input files, under the root directory.
To specify an output directory, supply -D <path> command, where path is relative to the root.
If unspecified, the default path is the root directory.
`./build/etac -D <path> --lex <source_files>`

## Tests
### Executing Test Harness
1. Go the the eth directory (/home/student/eth)
2. Execute these command: `eth -compilerpath ../shared -testpath ./tests/pa1 ./tests/pa1/ethScript`
`eth -compilerpath ../shared -testpath ./tests/pa2 ./tests/pa2/ethScript`
`eth -compilerpath ../shared -testpath ./tests/pa3 ./tests/pa3/ethScript`
`eth -compilerpath ../shared -testpath /home/student/eth/tests/pa3 ./tests/pa3/ethScript -workpath ../shared/eta-stdlib`
`eth -compilerpath ../shared -testpath ../shared/pa2_ta ../shared/test-harness/tests/pa2/ethScript`
`eth -compilerpath ../shared -testpath ../shared/tests/pa3-custom ../shared/tests/pa3-custom/ethScript`

### Executing Custom Unit Tests
1. Go the the project directory (/home/student/shared)
2. Execute this command: `./run-tests`

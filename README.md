### Run Instructions

#### To run this image on something that isn't an M1:
1. install docker
2. start the docker daemon
3. `docker pull charlessherk/cs4120-vm`
4. `docker build -t custom-compiler .`
5. `docker run -it -v <absolute path to project directory>:/home/student/shared custom-compiler`
6. enjoy your virtual experience

#### To run this on Apple Silicon:
1. install docker (brew install --cask docker)
2. start docker using `docker ps`
3. `docker pull charlessherk/cs4120-vm`
4. `docker build --platform linux/amd64 -t custom-compiler .`
5. `docker run -it --platform linux/amd64 -v <absolute path to project directory>:/home/student/shared custom-compiler`
6. enjoy your virtual experience


### Inside the Docker
1. Go the the eth directory (/home/student/eth)
2. Execute this command: `eth -compilerpath ../shared -testpath ./tests/pa1 ./tests/pa1/ethScript`
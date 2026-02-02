### Run Instructions

To run this image on something that isn't an M1:
1. install docker
2. start the docker daemon
3. `docker pull charlessherk/cs4120-vm`
4. `docker build -t custom-compiler .`
5. `docker run -it -v <absolute path to current directory>:/home/student/shared custom-compiler`
6. enjoy your virtual experience

To run this on Apple Silicon:
1. install docker (brew install --cask docker)
2. start docker using `docker ps`
3. `docker pull charlessherk/cs4120-vm`
4. `docker build --platform linux/amd64 -t custom-compiler .`
5. `docker run -it --platform linux/amd64 -v /Users/sebastianjean-francois/Projects/Compilers/shared:/home/student/shared charlessherk/cs4120-vm`
6. enjoy your virtual experience
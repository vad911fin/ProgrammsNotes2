// --md5:   27e4330e837ea30564e92ef27882bad2 cuda-repo-ubuntu2204-11-8-local_11.8.0-520.61.05-1_amd64.deb
// --       27e4330e837ea30564e92ef27882bad2
// md5sum cuda-repo-ubuntu2204-11-8-local_11.8.0-520.61.05-1_amd64.deb
// -- looks gcc 11.2

// -- gcc  9.5.0    C=/usr/bin/gcc-9    CXX=/usr/bin/g++-9
// -- gcc 10.5.0    C=/usr/bin/gcc-10   CXX=/usr/bin/g++-10
// -- gcc 11.4.0    C=/usr/bin/gcc      CXX=/usr/bin/g++
// -- gcc 12.3.0    C=/usr/bin/gcc-12   CXX=/usr/bin/g++-12

// -- sudo apt install gcc 11.2.0
// -- sudo apt-get install gcc-4.3
// -- That helped in my case. CUDA 11.8 with cuDNN 8.9.5 is working on driver 535, ubuntu 22.04 kernel 6.32

// wget https://developer.download.nvidia.com/compute/cuda/11.8.0/local_installers/cuda_11.8.0_520.61.05_linux.run
sudo sh cuda_11.8.0_520.61.05_linux.run


sudo update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-9 90 --slave /usr/bin/g++ g++ /usr/bin/g++-9 --slave /usr/bin/gcov gcov /usr/bin/gcov-9 
sudo update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-8 80 --slave /usr/bin/g++ g++ /usr/bin/g++-8 --slave /usr/bin/gcov gcov /usr/bin/gcov-8
sudo update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-7 70 --slave /usr/bin/g++ g++ /usr/bin/g++-7 --slave /usr/bin/gcov gcov /usr/bin/gcov-7




wget https://developer.download.nvidia.com/compute/cuda/repos/ubuntu2204/x86_64/cuda-ubuntu2204.pin
sudo mv cuda-ubuntu2204.pin /etc/apt/preferences.d/cuda-repository-pin-600
wget https://developer.download.nvidia.com/compute/cuda/11.8.0/local_installers/cuda-repo-ubuntu2204-11-8-local_11.8.0-520.61.05-1_amd64.deb
sudo dpkg -i cuda-repo-ubuntu2204-11-8-local_11.8.0-520.61.05-1_amd64.deb
sudo cp /var/cuda-repo-ubuntu2204-11-8-local/cuda-*-keyring.gpg /usr/share/keyrings/
sudo apt-get update
sudo apt-get -y install cuda

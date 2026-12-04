FROM golang:1.27.4

# install pyenv
RUN git clone -b v2.8.15 https://github.com/pyenv/pyenv.git /.pyenv
ENV PYENV_ROOT /.pyenv
ENV PATH ${PYENV_ROOT}/bin:${PYENV_ROOT}/shims:${PATH}

# install essentials to build python and ruby
RUN apt-get update
RUN apt-get install -y \
  build-essential \
  libbz2-dev \
  libffi-dev \
  libgdbm-dev \
  liblzma-dev \
  libncurses-dev \
  libreadline-dev \
  libsqlite3-dev \
  libssl-dev \
  libyaml-dev \
  openssl \
  uuid-dev \
  zlib1g-dev

# install python
ENV PYVER 3.15.2
RUN pyenv install ${PYVER}
RUN pyenv global ${PYVER}
RUN pip install --upgrade pip setuptools

# install rbenv
RUN git clone -b v1.3.2 https://github.com/rbenv/rbenv.git /.rbenv
ENV RBENV_ROOT /.rbenv
ENV PATH ${RBENV_ROOT}/bin:${RBENV_ROOT}/shims:${PATH}

# install ruby-build
RUN mkdir -p "$(rbenv root)"/plugins
RUN git clone -b v20261130 https://github.com/rbenv/ruby-build.git "$(rbenv root)"/plugins/ruby-build

# install ruby
ENV RBVER 4.0.10
RUN rbenv install ${RBVER}
RUN rbenv global ${RBVER}

# install cmake, googletest and the libraries V8 builds against
RUN apt-get install -y \
  cmake \
  libglib2.0-dev \
  libgtest-dev \
  pkg-config

# install swig
RUN apt-get install -y \
  autoconf \
  automake \
  bison \
  libpcre2-dev \
  libtool
RUN git clone -b v4.5.1 --depth 1 https://github.com/swig/swig.git /.swig
RUN cd /.swig && ./autogen.sh && ./configure && make && make install

# test v8eval
ADD . ${GOPATH}/src/github.com/sony/v8eval
WORKDIR ${GOPATH}/src/github.com/sony/v8eval
RUN ./build.sh test
RUN go/build.sh test
RUN python/build.sh test
RUN ruby/build.sh test

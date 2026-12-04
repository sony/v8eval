#!/usr/bin/env python

from setuptools import setup, Extension
from os import system, environ
from os.path import abspath, dirname, exists
from sys import platform


# set path variables
v8eval_root = abspath(dirname(__file__))
v8_dir = v8eval_root + '/v8'
py_dir = v8eval_root + '/python'
py_v8eval_dir = py_dir + '/v8eval'


# install v8 and build libv8eval.a
system(v8eval_root + '/build.sh')


# generate v8eval_wrap.cxx and v8eval.py
system('cp ' + v8eval_root + '/src/v8eval.h ' + py_v8eval_dir)
system('cp ' + v8eval_root + '/src/v8eval_python.h ' + py_v8eval_dir)
system('swig -c++ -python -outdir ' + py_v8eval_dir + ' -o '  + py_v8eval_dir + '/v8eval_wrap.cxx ' + py_v8eval_dir + '/v8eval.i')
system('cat ' + py_dir + '/_v8eval.py >> ' + py_v8eval_dir + '/v8eval.py')


# build _v8eval.so
if platform == 'linux' or platform == 'linux2':
    environ['CC'] = v8_dir + '/third_party/llvm-build/Release+Asserts/bin/clang'
    environ['CXX'] = v8_dir + '/third_party/llvm-build/Release+Asserts/bin/clang++'

include_dirs = [v8_dir, v8_dir + '/include']
library_dirs = [v8eval_root + '/build', v8_dir + '/out.gn/x64.release/obj']
libraries = ['v8eval',
             'v8eval_python',
             'v8_monolith']
extra_compile_args = ['-O3', '-std=c++20']
extra_link_args = []

if platform == 'darwin':
    extra_compile_args += ['-stdlib=libc++']
    libraries += ['c++']
    # libv8_monolith.a uses CoreFoundation for the local time zone.
    extra_link_args += ['-framework', 'CoreFoundation']

# libv8_monolith.a holds CREL relocations on Linux, which only lld reads.
if platform == 'linux' or platform == 'linux2':
    libraries += ['atomic', 'dl', 'pthread', 'rt', 'stdc++']
    extra_link_args += ['-fuse-ld=lld']

v8eval_module = Extension(
    '_v8eval',
    sources=[py_v8eval_dir + '/v8eval_wrap.cxx'],
    libraries=libraries,
    include_dirs=include_dirs,
    library_dirs=library_dirs,
    extra_compile_args=extra_compile_args,
    extra_link_args=extra_link_args)


# make description
description = 'Run JavaScript engine V8 in Python'
long_description = description
try:
    import pypandoc
    long_description = pypandoc.convert_file('README.md', 'rst')
except ImportError:
    pass


# workaround
system("rm -rf " + v8_dir + "/third_party/perfetto")


# setup v8eval package
setup(name='v8eval',
      version='0.3.2',
      author='Yoshiyuki Mineo',
      author_email='Yoshiyuki.Mineo@sony.com',
      license='MIT',
      url='https://github.com/sony/v8eval',
      description=description,
      long_description=long_description,
      keywords='v8 js javascript binding',
      ext_modules=[v8eval_module],
      py_modules=['v8eval'],
      package_dir={'': 'python/v8eval'},
      classifiers=['License :: OSI Approved :: MIT License',
                   'Programming Language :: Python :: 3',
                   'Programming Language :: Python :: 3.15',
                   'Programming Language :: Python :: Implementation :: CPython',
                   'Operating System :: POSIX :: Linux',
                   'Operating System :: MacOS :: MacOS X',
                   'Intended Audience :: Developers',
                   'Topic :: Software Development :: Libraries'])

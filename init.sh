#!/bin/bash

git submodule update --init --recursive

cd third_party/slang
git submodule update --init \
	external/fast_float \
	external/unordered_dense \
	external/miniz \
	external/lz4 \
	external/cmark \
	external/spirv-headers \
	external/spirv-tools \
	external/glslang \
	external/lua \
	external/slang-user-skills

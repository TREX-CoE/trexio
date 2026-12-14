#!/bin/bash

# Emit one translation unit: the prologue include, then the listed pieces, all
# in a single cat (one process per unit instead of one process per piece).
unit() {                                  # unit <output.c> <piece>...
  local out=$1; shift
  { printf '#include "trexio_front_prologue.h"\n'; cat "$@"; } > "$out"
}

# prefixes
cat prefix_front.c   > trexio.c
cat prefix_front.h   > trexio.h

# The generated config.h does not always live in the source tree: an
# object-directory build writes it into the build directory. Its location can
# therefore be given in TREXIO_CONFIG_H, and the in-source path is the default.
CONFIG_H=${TREXIO_CONFIG_H:-../../include/config.h}

if [[ ! -f ${CONFIG_H} ]] ; then
  echo "build.sh: ${CONFIG_H} not found; the version and the git hash" \
       "will fall back to placeholder values." >&2
fi

# parse the config-defined version attributes to pass them to the header files
VERSION_VAL=`grep "PACKAGE_VERSION" ${CONFIG_H} | cut -d " " -f 3`
VERSION_MAJOR_VAL=`grep "VERSION_MAJOR" ${CONFIG_H} | cut -d " " -f 3`
VERSION_MINOR_VAL=`grep "VERSION_MINOR" ${CONFIG_H} | cut -d " " -f 3`
VERSION_PATCH_VAL=`grep "VERSION_PATCH" ${CONFIG_H} | cut -d " " -f 3`

# parse the config-defined GIT_HASH to pass them to the header files
GIT_HASH_STR=`grep "GIT_HASH" ${CONFIG_H} | cut -d " " -f 3`

# grep some usefull constants from the config.h
echo "" >> trexio.h
echo "#define TREXIO_PACKAGE_VERSION ${VERSION_VAL:='0.0.0'}" >> trexio.h
echo "#define TREXIO_VERSION_MAJOR ${VERSION_MAJOR_VAL:=0}" >> trexio.h
echo "#define TREXIO_VERSION_MINOR ${VERSION_MINOR_VAL:=0}" >> trexio.h
echo "#define TREXIO_VERSION_PATCH ${VERSION_PATCH_VAL:=0}" >> trexio.h
echo "#define TREXIO_GIT_HASH ${GIT_HASH_STR:='0000'}" >> trexio.h
echo "" >> trexio.h

cat prefix_s_front.h > trexio_s.h
cat prefix_fortran.f90   > trexio_f.f90
cat prefix_python.py   > trexio.py

# append version string and attributes to the Fortran module file
echo "" >> trexio_f.f90
echo "character(len = 12) :: TREXIO_PACKAGE_VERSION = ${VERSION_VAL:='0.0.0'}" >> trexio_f.f90
echo "integer :: TREXIO_VERSION_MAJOR = ${VERSION_MAJOR_VAL}" >> trexio_f.f90
echo "integer :: TREXIO_VERSION_MINOR = ${VERSION_MINOR_VAL}" >> trexio_f.f90
echo "integer :: TREXIO_VERSION_PATCH = ${VERSION_PATCH_VAL}" >> trexio_f.f90
echo "character(len = 64) :: TREXIO_GIT_HASH = ${GIT_HASH_STR:='0000'}" >> trexio_f.f90
echo "" >> trexio_f.f90

# c front end: one translation unit per data category, so that the compiler can
# work on them in parallel. The front end has no include-only prefix file of its
# own, so every unit opens on the shared prologue header
# (trexio_front_prologue.h: header comment, config.h guard, system and TREXIO
# includes). trexio.c above is the exception, as prefix_front.c already starts
# with that very include.
unit trexio_front_has.c \
     populated/pop_has_attr_num_front.c \
     populated/pop_has_attr_str_front.c \
     populated/pop_has_buffered_front.c \
     populated/pop_has_dset_data_front.c \
     populated/pop_has_dset_sparse_front.c \
     populated/pop_has_dset_str_front.c \
     populated/pop_has_group_front.c \
     populated/pop_delete_group_front.c

unit trexio_front_determinant.c \
     has_determinant_front.c \
     read_determinant_front.c \
     write_determinant_front.c

unit trexio_front_attr.c \
     populated/pop_read_attr_num_32_front.c \
     populated/pop_read_attr_num_64_front.c \
     populated/pop_read_attr_num_def_front.c \
     populated/pop_read_attr_str_front.c \
     populated/pop_read_buffered_front.c \
     populated/pop_write_attr_num_32_front.c \
     populated/pop_write_attr_num_64_front.c \
     populated/pop_write_attr_num_def_front.c \
     populated/pop_write_attr_str_front.c \
     populated/pop_write_buffered_front.c

unit trexio_front_dset_data_read_32.c \
     populated/pop_read_dset_data_32_front.c \
     populated/pop_read_dset_data_32_safe_front.c \
     populated/pop_read_dset_data_def_front.c

unit trexio_front_dset_data_read_64.c \
     populated/pop_read_dset_data_64_front.c \
     populated/pop_read_dset_data_64_safe_front.c \
     populated/pop_read_dset_data_safe_def_front.c

unit trexio_front_dset_data_write_32.c \
     populated/pop_write_dset_data_32_front.c \
     populated/pop_write_dset_data_32_safe_front.c \
     populated/pop_write_dset_data_def_front.c

unit trexio_front_dset_data_write_64.c \
     populated/pop_write_dset_data_64_front.c \
     populated/pop_write_dset_data_64_safe_front.c \
     populated/pop_write_dset_data_safe_def_front.c

unit trexio_front_dset_sparse.c \
     populated/pop_read_dset_sparse_front.c \
     populated/pop_read_dset_sparse_size_front.c \
     populated/pop_write_dset_sparse_front.c

unit trexio_front_dset_str.c \
     populated/pop_read_dset_str_front.c \
     populated/pop_write_dset_str_front.c

cat populated/pop_*.h >> trexio.h
# add determinant part
cat hrw_determinant_front.h >> trexio.h

# private API header file
cat populated/private_pop_front.h >> trexio_private.h
echo "#endif" >> trexio_private.h

# fortran front end
cat populated/pop_*.f90  >> trexio_f.f90
# add determinant part
cat *_determinant_front_fortran.f90 >> trexio_f.f90
# add helper functions
cat helper_fortran.f90 >> trexio_f.f90
cat populated/pop_*.fh_90 >> trexio_f.f90

# python front end
cat basic_python.py >> trexio.py
cat populated/pop_*.py >> trexio.py
cat *_determinant_front.py >> trexio.py

# suffixes
cat suffix_s_front.h >> trexio_s.h
cat suffix_front.h   >> trexio.h
cat suffix_fortran.f90 >> trexio_f.f90

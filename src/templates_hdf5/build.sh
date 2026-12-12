#!/bin/bash

# Emit one translation unit: the back-end prologue, then the listed pieces, then
# the epilogue, all copied by a single cat (one process per unit instead of one
# per piece).
unit() {                                  # unit <output.c> <piece>...
  local out=$1; shift
  cat prefix_hdf5.c populated/pop_def_hdf5.c "$@" suffix_hdf5.c > "$out"
}

cat prefix_hdf5.h   > trexio_hdf5.h

# The HDF5 back end is assembled as one translation unit per data category, so
# that the compiler can work on them in parallel. prefix_hdf5.c holds the
# #include directives and opens the #ifdef HAVE_HDF5 guard that suffix_hdf5.c
# closes, so the two bracket every unit; populated/pop_def_hdf5.c is a list of
# group and attribute name macros that the pieces use, hence it is prepended to
# all of them.
unit trexio_hdf5.c \
     helpers_hdf5.c

unit trexio_hdf5_group.c \
     populated/pop_basic_hdf5.c \
     populated/pop_has_group_hdf5.c \
     populated/pop_delete_group_hdf5.c

unit trexio_hdf5_determinant.c \
     has_determinant_hdf5.c \
     read_determinant_hdf5.c \
     write_determinant_hdf5.c

unit trexio_hdf5_attr.c \
     populated/pop_has_attr_num_hdf5.c \
     populated/pop_read_attr_num_hdf5.c \
     populated/pop_write_attr_num_hdf5.c \
     populated/pop_has_attr_str_hdf5.c \
     populated/pop_read_attr_str_hdf5.c \
     populated/pop_write_attr_str_hdf5.c \
     populated/pop_has_buffered_hdf5.c \
     populated/pop_read_buffered_hdf5.c \
     populated/pop_write_buffered_hdf5.c

unit trexio_hdf5_read_dset_data.c \
     populated/pop_has_dset_data_hdf5.c \
     populated/pop_read_dset_data_hdf5.c

unit trexio_hdf5_write_dset_data.c \
     populated/pop_write_dset_data_hdf5.c

unit trexio_hdf5_dset_sparse.c \
     populated/pop_has_dset_sparse_hdf5.c \
     populated/pop_read_dset_sparse_hdf5.c \
     populated/pop_write_dset_sparse_hdf5.c

unit trexio_hdf5_dset_str.c \
     populated/pop_has_dset_str_hdf5.c \
     populated/pop_read_dset_str_hdf5.c \
     populated/pop_write_dset_str_hdf5.c

# private header file
cat populated/pop_struct_hdf5.h >> trexio_hdf5.h

cat populated/pop_hrw_*.h >> trexio_hdf5.h
cat populated/pop_delete_group_hdf5.h >> trexio_hdf5.h

cat hrw_determinant_hdf5.h >> trexio_hdf5.h

cat suffix_hdf5.h   >> trexio_hdf5.h

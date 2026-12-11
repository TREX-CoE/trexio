#!/bin/bash

# Assemble the in-memory back-end source files from the (populated) templates.
# Mirrors templates_text/build.sh.

# Emit one translation unit: the back-end prologue, then the listed pieces,
# copied by a single cat (one process per unit instead of one per piece).
unit() {                                  # unit <output.c> <piece>...
  local out=$1; shift
  cat prefix_memory.c "$@" > "$out"
}

cat prefix_memory.h   > trexio_memory.h

# The in-memory back end is assembled as one translation unit per data category,
# so that the compiler can work on them in parallel. prefix_memory.c holds
# nothing but #include directives, which makes it the prologue every unit starts
# with.
unit trexio_memory.c \
     basic_memory.c \
     populated/pop_basic_memory_group.c \
     has_determinant_memory.c \
     read_determinant_memory.c \
     write_determinant_memory.c

unit trexio_memory_group.c \
     populated/pop_has_group_memory.c \
     populated/pop_free_group_memory.c \
     populated/pop_read_group_memory.c \
     populated/pop_flush_group_memory.c \
     populated/pop_delete_group_memory.c

unit trexio_memory_attr.c \
     populated/pop_has_attr_num_memory.c \
     populated/pop_read_attr_num_memory.c \
     populated/pop_write_attr_num_memory.c \
     populated/pop_has_attr_str_memory.c \
     populated/pop_read_attr_str_memory.c \
     populated/pop_write_attr_str_memory.c \
     populated/pop_has_buffered_memory.c \
     populated/pop_read_buffered_memory.c \
     populated/pop_write_buffered_memory.c

unit trexio_memory_dset_data_read.c \
     populated/pop_has_dset_data_memory.c \
     populated/pop_read_dset_data_memory.c

unit trexio_memory_dset_data_write.c \
     populated/pop_write_dset_data_memory.c

unit trexio_memory_dset_sparse.c \
     populated/pop_has_dset_sparse_memory.c \
     populated/pop_read_dset_sparse_memory.c \
     populated/pop_write_dset_sparse_memory.c

unit trexio_memory_dset_str.c \
     populated/pop_has_dset_str_memory.c \
     populated/pop_read_dset_str_memory.c \
     populated/pop_write_dset_str_memory.c

# private header file
cat populated/pop_struct_memory_group_dset.h >> trexio_memory.h
cat populated/pop_struct_memory_group.h      >> trexio_memory.h
cat basic_memory.h                           >> trexio_memory.h

cat hrw_determinant_memory.h >> trexio_memory.h

cat populated/pop_hrw_group_memory.h   >> trexio_memory.h

cat populated/pop_free_group_memory.h    >> trexio_memory.h
cat populated/pop_read_group_memory.h    >> trexio_memory.h
cat populated/pop_flush_group_memory.h   >> trexio_memory.h
cat populated/pop_delete_group_memory.h  >> trexio_memory.h

cat populated/pop_hrw_dset_data_memory.h   >> trexio_memory.h
cat populated/pop_hrw_dset_str_memory.h    >> trexio_memory.h
cat populated/pop_hrw_dset_sparse_memory.h >> trexio_memory.h
cat populated/pop_hrw_attr_num_memory.h    >> trexio_memory.h
cat populated/pop_hrw_attr_str_memory.h    >> trexio_memory.h
cat populated/pop_hrw_buffered_memory.h    >> trexio_memory.h

cat suffix_memory.h   >> trexio_memory.h

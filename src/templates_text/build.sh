#!/bin/bash

# Emit one translation unit: the back-end prologue, then the listed pieces,
# copied by a single cat (one process per unit instead of one per piece).
unit() {                                  # unit <output.c> <piece>...
  local out=$1; shift
  cat prefix_text.c "$@" > "$out"
}

cat prefix_text.h   > trexio_text.h

# The text back end is assembled as one translation unit per data category, so
# that the compiler can work on them in parallel. prefix_text.c holds nothing
# but #include directives, which makes it the prologue every unit starts with.
unit trexio_text.c \
     basic_text.c \
     populated/pop_basic_text_group.c \
     has_determinant_text.c \
     read_determinant_text.c \
     write_determinant_text.c

unit trexio_text_read_group.c \
     populated/pop_read_group_text.c

unit trexio_text_group.c \
     populated/pop_has_group_text.c \
     populated/pop_free_group_text.c \
     populated/pop_flush_group_text.c \
     populated/pop_delete_group_text.c

unit trexio_text_attr.c \
     populated/pop_has_attr_num_text.c \
     populated/pop_read_attr_num_text.c \
     populated/pop_write_attr_num_text.c \
     populated/pop_has_attr_str_text.c \
     populated/pop_read_attr_str_text.c \
     populated/pop_write_attr_str_text.c \
     populated/pop_has_buffered_text.c \
     populated/pop_read_buffered_text.c \
     populated/pop_write_buffered_text.c

unit trexio_text_dset_data_read.c \
     populated/pop_has_dset_data_text.c \
     populated/pop_read_dset_data_text.c

unit trexio_text_dset_data_write.c \
     populated/pop_write_dset_data_text.c

unit trexio_text_dset_sparse.c \
     populated/pop_has_dset_sparse_text.c \
     populated/pop_read_dset_sparse_text.c \
     populated/pop_write_dset_sparse_text.c

unit trexio_text_dset_str.c \
     populated/pop_has_dset_str_text.c \
     populated/pop_read_dset_str_text.c \
     populated/pop_write_dset_str_text.c

# private header file
cat populated/pop_struct_text_group_dset.h >> trexio_text.h
cat populated/pop_struct_text_group.h >> trexio_text.h
cat basic_text.h   >> trexio_text.h

cat hrw_determinant_text.h >> trexio_text.h

cat populated/pop_hrw_group_text.h >> trexio_text.h

cat populated/pop_free_group_text.h >> trexio_text.h
cat populated/pop_read_group_text.h >> trexio_text.h
cat populated/pop_flush_group_text.h >> trexio_text.h
cat populated/pop_delete_group_text.h >> trexio_text.h

cat populated/pop_hrw_dset_data_text.h >> trexio_text.h
cat populated/pop_hrw_dset_str_text.h >> trexio_text.h
cat populated/pop_hrw_dset_sparse_text.h >> trexio_text.h
cat populated/pop_hrw_attr_num_text.h >> trexio_text.h
cat populated/pop_hrw_attr_str_text.h >> trexio_text.h
cat populated/pop_hrw_buffered_text.h >> trexio_text.h

cat suffix_text.h   >> trexio_text.h

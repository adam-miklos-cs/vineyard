#ifndef ELTE_OPERATING_SYSTEMS_MANAGER_H
#define ELTE_OPERATING_SYSTEMS_MANAGER_H

#include <stdint.h>

#define MAX_STR_SIZE 60

typedef enum { SUCCESS = 0, ERROR = 1, NOT_FOUND = 2 } status;

struct data {
  char location[MAX_STR_SIZE];
  char table[MAX_STR_SIZE];
  char type[MAX_STR_SIZE];
  uint32_t area;
  uint8_t damage;
  uint8_t is_deleted;
};

status init_database();

status reset_cursor();

status add_record(const struct data *new_record);

status get_next_record(struct data *out_record);

status get_record(uint32_t id, struct data *out_record);

status update_record(uint32_t id, const struct data *updated_record);

status delete_record(uint32_t id);

#endif

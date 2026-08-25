#include "manager.h"
#include <fcntl.h>
#include <unistd.h>

static int fd = -1;

status init_database() {
  fd = open("data", O_RDWR | O_CREAT, 0644);

  if (fd < 0) {
    return ERROR;
  }

  return SUCCESS;
}

status reset_cursor() {
  if (fd < 0)
    return ERROR;

  if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {
    return ERROR;
  }

  return SUCCESS;
}

status add_record(const struct data *new_record) {
  if (fd < 0)
    return ERROR;
  if (new_record == NULL)
    return ERROR;

  if (lseek(fd, 0, SEEK_END) == (off_t)-1) {
    return ERROR;
  }

  const ssize_t bytes_written = write(fd, new_record, sizeof(struct data));

  if (bytes_written == -1) {
    return ERROR;
  }
  if (bytes_written != sizeof(struct data)) {
    return ERROR;
  }

  return SUCCESS;
}

status get_next_record(struct data *out_record) {
  if (fd < 0)
    return ERROR;
  if (out_record == NULL)
    return ERROR;

  const ssize_t bytes_read = read(fd, out_record, sizeof(struct data));

  if (bytes_read == 0) {
    return NOT_FOUND;
  }
  if (bytes_read == -1) {
    return ERROR;
  }
  if (bytes_read != sizeof(struct data)) {
    return ERROR;
  }

  return SUCCESS;
}

status get_record(const uint32_t id, struct data *out_record) {
  if (fd < 0)
    return ERROR;
  if (out_record == NULL)
    return ERROR;

  if (lseek(fd, (off_t)id * sizeof(struct data), SEEK_SET) == (off_t)-1) {
    return ERROR;
  }

  const ssize_t bytes_read = read(fd, out_record, sizeof(struct data));

  if (bytes_read == 0) {
    return NOT_FOUND;
  }
  if (bytes_read == -1) {
    return ERROR;
  }
  if (bytes_read != sizeof(struct data)) {
    return ERROR;
  }

  return SUCCESS;
}

status update_record(const uint32_t id, const struct data *updated_record) {
  if (fd < 0)
    return ERROR;
  if (updated_record == NULL)
    return ERROR;

  if (lseek(fd, (off_t)id * sizeof(struct data), SEEK_SET) == (off_t)-1) {
    return ERROR;
  }

  const ssize_t bytes_written = write(fd, updated_record, sizeof(struct data));

  if (bytes_written == -1) {
    return ERROR;
  }
  if (bytes_written != sizeof(struct data)) {
    return ERROR;
  }

  return SUCCESS;
}

status delete_record(const uint32_t id) {
  struct data record;

  if (get_record(id, &record) != SUCCESS) {
    return ERROR;
  }

  record.is_deleted = 1;

  if (update_record(id, &record) != SUCCESS) {
    return ERROR;
  }

  return SUCCESS;
}

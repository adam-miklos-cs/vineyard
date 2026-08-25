#include "manager.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

void prompt_user(const char *message) {
  printf("%s", message);
  fflush(stdout);
}

int read_string(char *buffer, const int size) {
  if (fgets(buffer, size, stdin) != NULL) {
    const size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
      buffer[len - 1] = '\0';
    }
    return 0;
  }
  return 1;
}

int read_uint(uint32_t *out_val) {
  char buffer[MAX_STR_SIZE];
  if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
    return 1;
  }

  if (strchr(buffer, '-') != NULL) {
    return 1;
  }

  char *endptr;
  const unsigned long val = strtoul(buffer, &endptr, 10);

  if (endptr == buffer || (*endptr != '\n' && *endptr != '\0')) {
    return 1;
  }

  *out_val = (uint32_t)val;
  return 0;
}

void print_record(const int id, const struct data *record) {
  printf("[%d] Location: %s | Table: %s | Type: %s | Area: %u | Damage: %u%%\n",
         id, record->location, record->table, record->type, record->area,
         record->damage);
}

void handle_add() {
  struct data new_record = {0};

  printf("\n--- Add New Record ---\n");

  prompt_user("Enter location: ");
  if (read_string(new_record.location, MAX_STR_SIZE) == 1)
    return;

  prompt_user("Enter table: ");
  if (read_string(new_record.table, MAX_STR_SIZE) == 1)
    return;

  prompt_user("Enter grape type: ");
  if (read_string(new_record.type, MAX_STR_SIZE) == 1)
    return;

  prompt_user("Enter area: ");
  if (read_uint(&new_record.area) == 1) {
    fprintf(stderr, "Operation failed: Invalid numeric input.\n");
    return;
  }

  prompt_user("Enter damage percentage (0-100): ");
  uint32_t damage_input;
  if (read_uint(&damage_input) == 1 || damage_input > 100) {
    fprintf(stderr, "Operation failed: Invalid percentage.\n");
    return;
  }

  new_record.damage = (uint8_t)damage_input;
  new_record.is_deleted = 0;

  if (add_record(&new_record) == SUCCESS) {
    printf("Record successfully added.\n");
  } else {
    fprintf(stderr, "Operation failed: Data error.\n");
  }
}

void handle_list_all() {
  struct data current_record;
  int id = 0;
  int found = 0;

  printf("\n--- Complete Registry ---\n");
  reset_cursor();

  while (get_next_record(&current_record) == SUCCESS) {
    if (current_record.is_deleted == 0) {
      print_record(id, &current_record);
      found = 1;
    }
    id++;
  }

  if (!found) {
    printf("No active records found in the database.\n");
  }
}

void handle_list_by_location() {
  char target_location[MAX_STR_SIZE];
  struct data current_record;
  int id = 0;
  int found = 0;

  printf("\n--- Search Registry by Location ---\n");
  prompt_user("Enter target location: ");
  if (read_string(target_location, MAX_STR_SIZE) == 1)
    return;

  reset_cursor();
  while (get_next_record(&current_record) == SUCCESS) {
    if (current_record.is_deleted == 0 &&
        strcmp(current_record.location, target_location) == 0) {
      print_record(id, &current_record);
      found = 1;
    }
    id++;
  }

  if (!found) {
    printf("No records found matching the specified location.\n");
  }
}

void handle_list_by_type() {
  char target_type[MAX_STR_SIZE];
  struct data current_record;
  int id = 0;
  int found = 0;

  printf("\n--- Search Registry by Type ---\n");
  prompt_user("Enter target type: ");
  if (read_string(target_type, MAX_STR_SIZE) == 1)
    return;

  reset_cursor();

  while (get_next_record(&current_record) == SUCCESS) {
    if (current_record.is_deleted == 0 &&
        strcmp(current_record.type, target_type) == 0) {
      print_record(id, &current_record);
      found = 1;
    }
    id++;
  }

  if (!found) {
    printf("No records found matching the specified type.\n");
  }
}

void handle_update() {
  uint32_t id;
  struct data updated_record;

  printf("\n--- Update Existing Record ---\n");
  prompt_user("Enter record ID to update: ");

  if (read_uint(&id) == 1) {
    fprintf(stderr, "Operation failed: Invalid ID.\n");
    return;
  }

  if (get_record(id, &updated_record) != SUCCESS ||
      updated_record.is_deleted == 1) {
    fprintf(stderr,
            "Operation failed: Record not found or previously deleted.\n");
    return;
  }

  prompt_user("Enter new location: ");
  if (read_string(updated_record.location, MAX_STR_SIZE) == 1)
    return;

  prompt_user("Enter new table/parcel: ");
  if (read_string(updated_record.table, MAX_STR_SIZE) == 1)
    return;

  prompt_user("Enter new grape type: ");
  if (read_string(updated_record.type, MAX_STR_SIZE) == 1)
    return;

  prompt_user("Enter new area: ");
  if (read_uint(&updated_record.area) == 1) {
    fprintf(stderr, "Operation failed: Invalid numeric input.\n");
    return;
  }

  prompt_user("Enter new damage percentage (0-100): ");
  uint32_t damage_input;
  if (read_uint(&damage_input) == 1 || damage_input > 100) {
    fprintf(stderr, "Operation failed: Invalid percentage.\n");
    return;
  }

  updated_record.damage = (uint8_t)damage_input;

  if (update_record(id, &updated_record) == SUCCESS) {
    printf("Record successfully updated.\n");
  } else {
    fprintf(stderr, "Operation failed: Data error.\n");
  }
}

void handle_delete() {
  uint32_t id;

  printf("\n--- Delete Record ---\n");
  prompt_user("Enter record ID to delete: ");

  if (read_uint(&id) == 1) {
    fprintf(stderr, "Operation failed: Invalid ID format.\n");
    return;
  }

  if (delete_record(id) == SUCCESS) {
    printf("Record successfully deleted.\n");
  } else {
    fprintf(stderr, "Operation failed: Record not found or data error.\n");
  }
}

void handle_prevention() {
  int destructor_pipe[2];
  int preventer_pipe[2];

  sigset_t wait_set;
  sigemptyset(&wait_set);
  sigaddset(&wait_set, SIGUSR1);
  sigaddset(&wait_set, SIGUSR2);

  if (sigprocmask(SIG_BLOCK, &wait_set, nullptr) == -1) {
    fprintf(stderr, "Operation failed: Could not block ready signals - %s\n",
            strerror(errno));
    return;
  }

  if (pipe(destructor_pipe) == -1) {
    fprintf(stderr, "Operation failed: Could not create destructor pipe - %s\n",
            strerror(errno));
    return;
  }

  if (pipe(preventer_pipe) == -1) {
    fprintf(stderr, "Operation failed: Could not create preventer pipe - %s\n",
            strerror(errno));
    close(destructor_pipe[0]);
    close(destructor_pipe[1]);
    return;
  }

  const pid_t destructor_pid = fork();

  if (destructor_pid == -1) {
    fprintf(stderr,
            "Operation failed: Could not spawn destructor process - %s\n",
            strerror(errno));
    close(destructor_pipe[0]);
    close(destructor_pipe[1]);
    close(preventer_pipe[0]);
    close(preventer_pipe[1]);
    return;
  }

  if (destructor_pid == 0) {
    close(destructor_pipe[1]);
    close(preventer_pipe[0]);
    close(preventer_pipe[1]);

    kill(getppid(), SIGUSR1);

    struct data incoming_record;
    while (read(destructor_pipe[0], &incoming_record, sizeof(struct data)) >
           0) {
      printf("[Destructor] Attention Chief Engineer of %s, parcel %s! By order "
             "of the National Vineyards Authority, as part of the protection "
             "measures against Flavescence dorée, you are hereby instructed to "
             "immediately destroy the vineyard.\n",
             incoming_record.location, incoming_record.table);
    }

    close(destructor_pipe[0]);

    printf("[Destructor] I have issued the order to destroy the hazardous "
           "areas.\n");
    exit(EXIT_SUCCESS);
  }

  const pid_t preventer_pid = fork();

  if (preventer_pid == -1) {
    fprintf(stderr,
            "Operation failed: Could not spawn preventer process - %s\n",
            strerror(errno));
    close(destructor_pipe[0]);
    close(destructor_pipe[1]);
    close(preventer_pipe[0]);
    close(preventer_pipe[1]);
    waitpid(destructor_pid, nullptr, 0);
    return;
  }

  if (preventer_pid == 0) {
    close(preventer_pipe[1]);
    close(destructor_pipe[0]);
    close(destructor_pipe[1]);

    kill(getppid(), SIGUSR2);

    struct data incoming_record;
    while (read(preventer_pipe[0], &incoming_record, sizeof(struct data)) > 0) {
      printf("[Preventer] Attention Chief Engineer of %s, parcel %s! The "
             "national spring prevention campaign is commencing. Please ensure "
             "no local spraying operations are initiated.\n",
             incoming_record.location, incoming_record.table);
    }

    close(preventer_pipe[0]);

    printf("[Preventer] I have issued the notice for chemical protection "
           "measures.\n");
    exit(EXIT_SUCCESS);
  }

  close(destructor_pipe[0]);
  close(preventer_pipe[0]);

  prompt_user("[Inspector] Waiting for commissioners to report ready...\n");

  int received_signal;
  int destructor_confirmed = 0;
  int preventer_confirmed = 0;

  while (destructor_confirmed == 0 || preventer_confirmed == 0) {
    sigwait(&wait_set, &received_signal);

    if (received_signal == SIGUSR1)
      destructor_confirmed = 1;
    if (received_signal == SIGUSR2)
      preventer_confirmed = 1;
  }

  sigprocmask(SIG_UNBLOCK, &wait_set, nullptr);

  prompt_user(
      "[Inspector] Both commissioners are ready. Streaming registry data...\n");

  reset_cursor();
  struct data current_record;

  while (get_next_record(&current_record) == SUCCESS) {
    if (current_record.is_deleted == 0) {
      if (current_record.damage >= 30) {
        write(destructor_pipe[1], &current_record, sizeof(struct data));
      } else {
        write(preventer_pipe[1], &current_record, sizeof(struct data));
      }
    }
  }

  close(destructor_pipe[1]);
  close(preventer_pipe[1]);

  waitpid(destructor_pid, nullptr, 0);
  waitpid(preventer_pid, nullptr, 0);

  printf("[Inspector] Report to the Minister of Agriculture: Spring "
         "destruction and protection operations have been concluded.\n");

  exit(EXIT_SUCCESS);
}

int main() {
  if (init_database() != SUCCESS) {
    fprintf(stderr, "ERROR: Failed to initialize the data file.\n");
    return 1;
  }

  uint32_t choice = 0;

  while (1) {
    printf("\n=== VINEYARD REGISTRY SYSTEM ===\n");
    printf("1. Add new record\n");
    printf("2. List all records\n");
    printf("3. List records by location\n");
    printf("4. List records by type\n");
    printf("5. Update an existing record\n");
    printf("6. Delete a record\n");
    printf("================================\n");
    printf("7. Start prevention\n");
    printf("================================\n");
    printf("8. Exit\n");

    prompt_user("Select an operation: ");

    if (read_uint(&choice) == 1) {
      fprintf(stderr,
              "Invalid input detected. Please enter a valid numeric option.\n");
      continue;
    }

    switch (choice) {
    case 1:
      handle_add();
      break;
    case 2:
      handle_list_all();
      break;
    case 3:
      handle_list_by_location();
      break;
    case 4:
      handle_list_by_type();
      break;
    case 5:
      handle_update();
      break;
    case 6:
      handle_delete();
      break;
    case 7:
      handle_prevention();
      break;
    case 8:
      return 0;
    default:
      fprintf(stderr,
              "Unrecognized option. Please select a valid menu item.\n");
    }
  }
}

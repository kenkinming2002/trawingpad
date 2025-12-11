#include <libevdev/libevdev.h>
#include <libevdev/libevdev-uinput.h>

#include <sys/types.h>

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct libevdev *find_device(void)
{
  int rc;

  DIR *dirp = opendir("/dev/input");
  if(!dirp)
  {
    fprintf(stderr, "error: failed to open /dev/input: %s\n", strerror(errno));
    exit(EXIT_FAILURE);
  }

  for(;;)
  {
    errno = 0;

    struct dirent *dirent = readdir(dirp);
    if(!dirent)
      break;

    if(dirent->d_type != DT_CHR)
      continue;

    if(strncmp(dirent->d_name, "event", 5) != 0)
      continue;

    char path[PATH_MAX];
    snprintf(path, sizeof path, "/dev/input/%s", dirent->d_name);

    int fd = open(path, O_RDONLY);
    if(fd == -1)
    {
      fprintf(stderr, "warning: failed to open input device %s: %s\n", path, strerror(errno));
      continue;
    }

    struct libevdev *dev = NULL;
    if((rc = libevdev_new_from_fd(fd, &dev)) != 0)
    {
      fprintf(stderr, "warning: failed to create evdev device from %s: %s\n", path, strerror(-rc));
      continue;
    }

    if(libevdev_has_property(dev, INPUT_PROP_POINTER))
    {
      closedir(dirp);
      return dev;
    }

    libevdev_free(dev);
  }

  if(errno != 0)
  {
    fprintf(stderr, "error: failed to enumerate /dev/input: %s\n", strerror(errno));
    exit(EXIT_FAILURE);
  }

  fprintf(stderr, "error: no suitable device found\n");
  fprintf(stderr, "error: please check that /dev/input/event* is accessible.\n");
  fprintf(stderr, "error: you may have to add yourself to the input group.\n");
  exit(EXIT_FAILURE);
}

static struct libevdev_uinput *create_uinput_device(struct libevdev *dev)
{
  int rc;

  const char *old_name = libevdev_get_name(dev);
  size_t old_name_length = strlen(old_name);

  const char *suffix = " (trawingpad)";
  size_t suffix_length = strlen(suffix);

  char *new_name = malloc(old_name_length + suffix_length + 1);
  snprintf(new_name, old_name_length + suffix_length + 1, "%s%s", old_name, suffix);
  libevdev_set_name(dev, new_name);
  free(new_name);

  libevdev_enable_property(dev, INPUT_PROP_DIRECT);
  libevdev_disable_property(dev, INPUT_PROP_POINTER);

  struct libevdev_uinput *uinput;
  if((rc = libevdev_uinput_create_from_device(dev, LIBEVDEV_UINPUT_OPEN_MANAGED, &uinput)) < 0)
  {
    fprintf(stderr, "warn: failed to create evdev uinput device: %s\n", strerror(-rc));
    exit(EXIT_FAILURE);
  }
  return uinput;
}


int main()
{
  int rc;

  struct libevdev *dev = find_device();
  struct libevdev_uinput *uinput = create_uinput_device(dev);
  for(int flag = LIBEVDEV_READ_FLAG_NORMAL | LIBEVDEV_READ_FLAG_BLOCKING;;)
  {
    struct input_event ev;
    if((rc = libevdev_next_event(dev, flag, &ev)) < 0 && rc != -EAGAIN)
    {
      fprintf(stderr, "error: Failed to create evdev uinput device: %s\n", strerror(-rc));
      exit(EXIT_FAILURE);
    }

    // We will only receive this whenever we finish handling a EV_SYN
    // SYN_DROPPED event since we read in blocking mode. There is no event to
    // handle in such a case.
    if(rc == -EAGAIN)
    {
      flag = LIBEVDEV_READ_FLAG_NORMAL | LIBEVDEV_READ_FLAG_BLOCKING;
      continue;
    }

    // We receive a EV_SYN SYN_DROPPED event. We cannot simply propagate this
    // since other programs reading from our virtual device cannot query the
    // state of the real device from the virtual device - but that is what you
    // are supposed to do in case of such a event. We read again with
    // LIBEVDEV_READ_FLAG_SYNC and let libevdev do the hard work for us.
    if(ev.type != EV_SYN || ev.code != SYN_DROPPED)
      libevdev_uinput_write_event(uinput, ev.type, ev.code, ev.value);

    // We get sync. We do sync.
    if(rc == LIBEVDEV_READ_STATUS_SYNC)
      flag = LIBEVDEV_READ_FLAG_SYNC;

  }
}


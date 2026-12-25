// Date and time returned by datetime(), in UTC.
// Shared by the kernel and user programs.
struct datetime {
  int year;
  int month;
  int day;
  int hour;
  int minute;
  int second;
};

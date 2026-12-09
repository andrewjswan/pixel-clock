## Time Zones

!!! warning "ESPHome 2026.4 and newer"
    Time zones moved off the device. Since `2026.4` the POSIX string is parsed at compile time (or
    supplied by Home Assistant) into **one global zone** shared by every time component, and since
    `2026.9` `RealTimeClock::set_timezone()` no longer exists.

    Two consequences matter here:

    - a text entity can no longer push a zone into a clock, and
    - `localtime()` in a lambda returns **UTC**, because ESPHome no longer calls `setenv("TZ")`.

    The old pattern of calling `id(my_time)->set_timezone(...)`, `id(pixel_clock_time)->set_timezone(...)`
    and then `call_setup()` no longer compiles. Use the [`posix_tz`](https://github.com/trip5/esphome-posix-tz)
    helper component instead, which parses the POSIX string on the device and applies it to the global
    zone.

### Using the package

The package is self contained: it brings the component, a fallback zone, and the entity.

``` { .yaml .copy }
packages:
  timezone: !include packages/pixel_clock_timezone.yaml
```

It expects the usual `time:` block with a sntp clock named `net_time`, because it adds the zone to
that component (`id: !extend net_time`) rather than declaring a second clock.

The entity it creates is named **Time Zone POSIX** with the id `timezone_text`, the same names used
in the inline example below and in the clock configurations. Only the *name* forms the Home Assistant
entity id, so the entity appears as `text.<device>_time_zone_posix`; the ESPHome id is internal.

Override the default with a substitution of your own:

``` { .yaml .copy }
substitutions:
  time_zone: "AST4ADT,M3.2.0,M11.1.0" # Atlantic, DST aware
```

### Using it inline

Same wiring, spelled out, for configurations that do not include packages:

``` { .yaml .copy }
substitutions:
  time_zone: "AST4ADT,M3.2.0,M11.1.0"

external_components:
  - source:
      type: git
      url: https://github.com/trip5/esphome-posix-tz
      ref: main
    refresh: always
    components: [ posix_tz ]

# required, otherwise posix_tz.h is not on the include path of the lambdas
posix_tz:

esphome:
  on_boot:
    - priority: -100
      then:
        - lambda: |-
            if (!posix_tz::set_timezone(id(timezone_text).state))
              posix_tz::set_timezone("${time_zone}");

time:
  - platform: sntp
    id: my_time
    timezone: "${time_zone}" # codegen default and what enables USE_TIME_TIMEZONE
    update_interval: 8h
    on_time_sync:
      then:
        - ds1307.write_time:
  - platform: ds1307
    update_interval: never
    id: pixel_clock_time

text:
  - platform: template
    name: "Time Zone POSIX"
    id: timezone_text
    optimistic: true
    min_length: 0
    max_length: 45
    mode: text
    restore_value: true
    initial_value: "${time_zone}"
    icon: mdi:airplane-time
    entity_category: config
    disabled_by_default: true
    on_value:
      then:
        - delay: 250ms # let the state settle before acting on it
        - lambda: |-
            // invalid input changes nothing, so the entity reverts to the default zone
            if (!posix_tz::set_timezone(x)) {
              auto call = id(timezone_text).make_call();
              call.set_value("${time_zone}");
              call.perform();
            }
```

### Why it works this way

- **One call, not one per clock.** The zone is global, so a single `posix_tz::set_timezone()` covers
  the sntp clock, the RTC and the display. `ds1307.write_time` then stores and reads local time
  consistently, because both sides go through the same global zone.
- **No restart and no re-sync.** The display asks `clock->now()` on every tick
  ([`pixel_clock_queue.cpp`](../components/pixel_clock/pixel_clock_queue.cpp)), so a new zone shows up
  on the next frame. This is why `call_setup()` is gone: it forced a re-sync, and waiting for WiFi
  before applying a zone was what caused the boot-loop class of bug.
- **No WiFi wait.** A POSIX zone is pure local arithmetic. The `on_boot` lambda applies a zone
  restored from flash before anything needs it, and does not depend on the text entity's `on_value`
  firing during restore.
- **`timezone:` must stay in the YAML.** ESPHome only compiles its zone support
  (`USE_TIME_TIMEZONE`) when a timezone is configured somewhere. Without it, `posix_tz::set_timezone()`
  logs `Time zone support (USE_TIME_TIMEZONE) is not enabled`, returns false, and the entity reverts on
  every edit.

### Checking it works

On boot, look for the component's own config block in the log:

``` { .text .copy }
[I][posix_tz]: POSIX TZ:
[I][posix_tz]:   Time zone parsing: enabled
[I][posix_tz]: Time zone set to 'AST4ADT,M3.2.0,M11.1.0'
```

`Time zone parsing: enabled` is the line that matters. Then set the entity and watch the clock change
within a second, without a reboot.

### POSIX strings, not IANA names

The value must be a POSIX TZ string such as `EST5EDT,M3.2.0,M11.1.0` or `EET-2EEST,M3.5.0/3,M10.5.0/4`.
An IANA name such as `Europe/Kyiv` cannot be parsed on the device, so it is rejected and the entity
reverts. `max_length: 45` leaves room for rules with explicit DST times, for example
`<+0430>-4:30<+0330>,M3.5.0/0,M10.5.0/0` (40 characters).

!!! note
    A zone restored from flash is applied at boot priority `-100`, while the RTC is read at priority
    `600`. If you keep a non default zone, the very first RTC read can therefore be interpreted with
    the compile time zone until the next sync, which rewrites the RTC anyway.

!!! note
    Original device-side time zone support was requested in
    [issues/56](https://github.com/andrewjswan/pixel-clock/issues/56); the current component lives at
    [trip5/esphome-posix-tz](https://github.com/trip5/esphome-posix-tz).

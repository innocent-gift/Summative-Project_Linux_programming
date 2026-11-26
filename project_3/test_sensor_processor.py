import sensor_processor as sp


def expect_error(label, exc_types, fn, *args):
    try:
        res = fn(*args)
        print(f"[FAIL] {label}: expected {exc_types}, got {res!r}")
    except exc_types as exc:
        print(f"[PASS] {label}: raised {type(exc).__name__}: {exc}")


def main():
    readings = [10.5, 25.0, 110.0, 35.5]
    range_readings = [10.0, 25.0, 40.0, 15.0]
    ma_readings = [10.0, 20.0, 30.0, 40.0]

    print("=== Valid Function Calls ===")
    filtered = sp.filter_readings(readings, 20.0, 40.0)
    print("filter_readings([10.5, 25.0, 110.0, 35.5], 20.0, 40.0) ->", filtered)

    outliers = sp.count_outliers(readings, 20.0, 40.0)
    print("count_outliers([10.5, 25.0, 110.0, 35.5], 20.0, 40.0)  ->", outliers)

    ma = sp.moving_average(ma_readings, 2)
    print("moving_average([10.0, 20.0, 30.0, 40.0], 2)           ->", ma)

    # Also test tuple input
    max_diff = sp.maximum_difference(tuple(range_readings))
    print("maximum_difference((10.0, 25.0, 40.0, 15.0))          ->", max_diff)

    summary = sp.sensor_summary(range_readings)
    print("sensor_summary([10.0, 25.0, 40.0, 15.0])              ->", summary)

    print("\n=== Empty & Invalid Input Tests ===")
    expect_error("Empty list", ValueError, sp.sensor_summary, [])
    expect_error("Unsupported dict type", TypeError, sp.maximum_difference, {"a": 1.0})
    expect_error("Invalid window (0)", ValueError, sp.moving_average, ma_readings, 0)
    expect_error("Invalid min > max", ValueError, sp.filter_readings, readings, 50.0, 20.0)
    expect_error("Non-numeric element", TypeError, sp.sensor_summary, [10.0, "bad", 20.0])


if __name__ == "__main__":
    main()

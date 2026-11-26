# Project 3: Python C Extension for IoT Sensor Data Filtering and Analysis (`sensor_processor`)

## Compilation

Build the native `sensor_processor` extension module in place using `setuptools`:

```bash
python3 setup.py build_ext --inplace
```

## Execution

Run the Python test suite to exercise all five C extension functions and edge/error cases:

```bash
python3 test_sensor_processor.py
```

## Inputs

The `sensor_processor` module accepts Python `list` or `tuple` inputs containing numeric (`int` or `float`) sensor readings across five functions:

```python
import sensor_processor

readings = [10.5, 25.0, 110.0, 35.5]
series = [10.0, 20.0, 30.0, 40.0]

filtered = sensor_processor.filter_readings(readings, 20.0, 40.0)
outliers = sensor_processor.count_outliers(readings, 20.0, 40.0)
averages = sensor_processor.moving_average(series, 2)
diff = sensor_processor.maximum_difference([10.0, 25.0, 40.0, 15.0])
summary = sensor_processor.sensor_summary(series)
```

Edge and invalid input cases tested include empty sequences (`[]`), invalid window sizes (`0`, negative, or greater than length), invalid bounds (`minimum > maximum`), and non-sequence or non-numeric types.

## Expected Output

Running valid inputs produces filtered lists, outlier counts, moving-average lists, max-min differences, and summary dictionaries:

```text
Filtered: [25.0, 35.5]
Outliers: 2
Moving average: [15.0, 25.0, 35.0]
Max difference: 30.0
Summary: {'samples': 4, 'minimum': 10.0, 'maximum': 40.0, 'average': 25.0, 'above_average': 2}
```

Invalid or empty inputs raise appropriate Python exceptions (`ValueError` or `TypeError`):

```text
ValueError / TypeError raised as expected for empty, out-of-range, or invalid type inputs.
```

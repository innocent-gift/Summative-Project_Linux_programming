#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include <float.h>
#include <stddef.h>

/* ============================================================================
 * Helper: extract_doubles
 * Converts a Python list or tuple into a newly allocated C double array.
 * - Explicitly rejects non-list/non-tuple types (e.g., dicts, sets, strings,
 *   ints) with TypeError as required by the module specification.
 * - Rejects empty sequences with ValueError.
 * - Converts each element via PyFloat_AsDouble(), raising TypeError if an
 *   element is non-numeric or OverflowError/SystemError if conversion fails.
 * - Caller owns the returned double* and must PyMem_Free() it.
 * - Time complexity: O(n), where n is the number of sensor samples.
 * ============================================================================ */
static double *extract_doubles(PyObject *seq_obj, Py_ssize_t *out_len) {
    if (!PyList_Check(seq_obj) && !PyTuple_Check(seq_obj)) {
        PyErr_SetString(PyExc_TypeError, "Sensor data must be a list or tuple.");
        return NULL;
    }

    Py_ssize_t len = PySequence_Fast_GET_SIZE(seq_obj);
    if (len <= 0) {
        PyErr_SetString(PyExc_ValueError, "Sensor data cannot be empty.");
        return NULL;
    }

    /* Fast sequence gives borrowed item pointers without extra refcount overhead */
    PyObject *fast_seq = PySequence_Fast(seq_obj, "Failed to access sequence items.");
    if (!fast_seq) {
        return NULL;
    }

    PyObject **items = PySequence_Fast_ITEMS(fast_seq);
    double *values = (double *)PyMem_Malloc((size_t)len * sizeof(double));
    if (!values) {
        Py_DECREF(fast_seq);
        PyErr_NoMemory();
        return NULL;
    }

    for (Py_ssize_t i = 0; i < len; i++) {
        /* Reject booleans explicitly since bool is a subclass of int in Python */
        if (PyBool_Check(items[i])) {
            PyMem_Free(values);
            Py_DECREF(fast_seq);
            PyErr_SetString(PyExc_TypeError, "Sensor readings must be numeric, not boolean.");
            return NULL;
        }

        double val = PyFloat_AsDouble(items[i]);
        if (val == -1.0 && PyErr_Occurred()) {
            PyMem_Free(values);
            Py_DECREF(fast_seq);
            return NULL;
        }
        values[i] = val;
    }

    Py_DECREF(fast_seq);
    *out_len = len;
    return values;
}

/* Helper: validate_bounds
 * Ensures minimum <= maximum and neither is NaN.
 * Raises ValueError on invalid range.
 */
static int validate_bounds(double minimum, double maximum) {
    if (minimum != minimum || maximum != maximum) {
        PyErr_SetString(PyExc_ValueError, "Minimum and maximum must not be NaN.");
        return -1;
    }
    if (minimum > maximum) {
        PyErr_SetString(PyExc_ValueError, "Minimum cannot be greater than maximum.");
        return -1;
    }
    return 0;
}

/* ============================================================================
 * 1. filter_readings(data, minimum, maximum)
 * Returns a new Python list of readings x where: minimum <= x <= maximum.
 * Time complexity: O(n).
 * ============================================================================ */
static PyObject *py_filter_readings(PyObject *self, PyObject *args) {
    PyObject *data_obj;
    double minimum, maximum;

    if (!PyArg_ParseTuple(args, "Odd", &data_obj, &minimum, &maximum)) {
        return NULL;
    }

    if (validate_bounds(minimum, maximum) < 0) {
        return NULL;
    }

    Py_ssize_t len = 0;
    double *values = extract_doubles(data_obj, &len);
    if (!values) {
        return NULL;
    }

    PyObject *result_list = PyList_New(0);
    if (!result_list) {
        PyMem_Free(values);
        return NULL;
    }

    for (Py_ssize_t i = 0; i < len; i++) {
        if (values[i] >= minimum && values[i] <= maximum) {
            PyObject *py_val = PyFloat_FromDouble(values[i]);
            if (!py_val) {
                Py_DECREF(result_list);
                PyMem_Free(values);
                return NULL;
            }
            /* PyList_Append increments py_val's refcount, so we DECREF our local ref */
            if (PyList_Append(result_list, py_val) < 0) {
                Py_DECREF(py_val);
                Py_DECREF(result_list);
                PyMem_Free(values);
                return NULL;
            }
            Py_DECREF(py_val);
        }
    }

    PyMem_Free(values);
    return result_list;
}

/* ============================================================================
 * 2. count_outliers(data, minimum, maximum)
 * Counts readings x where: x < minimum OR x > maximum.
 * Returns a Python integer (PyLong).
 * Time complexity: O(n).
 * ============================================================================ */
static PyObject *py_count_outliers(PyObject *self, PyObject *args) {
    PyObject *data_obj;
    double minimum, maximum;

    if (!PyArg_ParseTuple(args, "Odd", &data_obj, &minimum, &maximum)) {
        return NULL;
    }

    if (validate_bounds(minimum, maximum) < 0) {
        return NULL;
    }

    Py_ssize_t len = 0;
    double *values = extract_doubles(data_obj, &len);
    if (!values) {
        return NULL;
    }

    Py_ssize_t outliers = 0;
    for (Py_ssize_t i = 0; i < len; i++) {
        if (values[i] < minimum || values[i] > maximum) {
            outliers++;
        }
    }

    PyMem_Free(values);
    return PyLong_FromSsize_t(outliers);
}

/* ============================================================================
 * 3. moving_average(data, window)
 * Computes simple moving averages over contiguous windows of size w:
 *   avg[i] = (1 / w) * sum_{k=i}^{i+w-1} x[k], for 0 <= i <= n - w.
 * Uses a sliding-window sum in O(n) time instead of recomputing w items per
 * step (which would be O(n * w)).
 * Window must satisfy: 1 <= window <= len(data).
 * ============================================================================ */
static PyObject *py_moving_average(PyObject *self, PyObject *args) {
    PyObject *data_obj;
    Py_ssize_t window;

    if (!PyArg_ParseTuple(args, "On", &data_obj, &window)) {
        return NULL;
    }

    Py_ssize_t len = 0;
    double *values = extract_doubles(data_obj, &len);
    if (!values) {
        return NULL;
    }

    if (window <= 0 || window > len) {
        PyMem_Free(values);
        PyErr_SetString(PyExc_ValueError, "Window size must be between 1 and len(data).");
        return NULL;
    }

    Py_ssize_t out_count = len - window + 1;
    PyObject *result_list = PyList_New(out_count);
    if (!result_list) {
        PyMem_Free(values);
        return NULL;
    }

    double window_sum = 0.0;
    double w_double = (double)window;

    /* Initial window sum: x[0] + ... + x[window - 1] */
    for (Py_ssize_t i = 0; i < window; i++) {
        window_sum += values[i];
    }

    PyObject *first_avg = PyFloat_FromDouble(window_sum / w_double);
    if (!first_avg) {
        Py_DECREF(result_list);
        PyMem_Free(values);
        return NULL;
    }
    /* PyList_SET_ITEM steals the reference to first_avg */
    PyList_SET_ITEM(result_list, 0, first_avg);

    /* Slide the window across remaining elements */
    for (Py_ssize_t i = 1; i < out_count; i++) {
        window_sum = window_sum - values[i - 1] + values[i + window - 1];
        PyObject *avg_obj = PyFloat_FromDouble(window_sum / w_double);
        if (!avg_obj) {
            Py_DECREF(result_list);
            PyMem_Free(values);
            return NULL;
        }
        PyList_SET_ITEM(result_list, i, avg_obj);
    }

    PyMem_Free(values);
    return result_list;
}

/* ============================================================================
 * 4. maximum_difference(data)
 * Formula: range = max(x) - min(x).
 * Returns a Python float.
 * Time complexity: O(n).
 * ============================================================================ */
static PyObject *py_maximum_difference(PyObject *self, PyObject *args) {
    PyObject *data_obj;

    if (!PyArg_ParseTuple(args, "O", &data_obj)) {
        return NULL;
    }

    Py_ssize_t len = 0;
    double *values = extract_doubles(data_obj, &len);
    if (!values) {
        return NULL;
    }

    double min_val = values[0];
    double max_val = values[0];

    for (Py_ssize_t i = 1; i < len; i++) {
        if (values[i] < min_val) {
            min_val = values[i];
        }
        if (values[i] > max_val) {
            max_val = values[i];
        }
    }

    double diff = max_val - min_val;
    PyMem_Free(values);
    return PyFloat_FromDouble(diff);
}

/* ============================================================================
 * 5. sensor_summary(data)
 * Computes:
 *   samples       = n
 *   minimum       = min(x)
 *   maximum       = max(x)
 *   average       = (1 / n) * sum_{i=0}^{n-1} x[i]
 *   above_average = count of x[i] > average
 * Returns a new Python dictionary.
 * Time complexity: O(n) (two linear passes: one for min/max/sum, one for count > mean).
 * ============================================================================ */
static PyObject *py_sensor_summary(PyObject *self, PyObject *args) {
    PyObject *data_obj;

    if (!PyArg_ParseTuple(args, "O", &data_obj)) {
        return NULL;
    }

    Py_ssize_t len = 0;
    double *values = extract_doubles(data_obj, &len);
    if (!values) {
        return NULL;
    }

    double min_val = values[0];
    double max_val = values[0];
    double sum = 0.0;

    for (Py_ssize_t i = 0; i < len; i++) {
        if (values[i] < min_val) {
            min_val = values[i];
        }
        if (values[i] > max_val) {
            max_val = values[i];
        }
        sum += values[i];
    }

    double mean = sum / (double)len;
    Py_ssize_t above_mean = 0;

    for (Py_ssize_t i = 0; i < len; i++) {
        if (values[i] > mean) {
            above_mean++;
        }
    }

    PyMem_Free(values);

    PyObject *dict = PyDict_New();
    if (!dict) {
        return NULL;
    }

    PyObject *py_samples = PyLong_FromSsize_t(len);
    PyObject *py_min = PyFloat_FromDouble(min_val);
    PyObject *py_max = PyFloat_FromDouble(max_val);
    PyObject *py_avg = PyFloat_FromDouble(mean);
    PyObject *py_above = PyLong_FromSsize_t(above_mean);

    if (!py_samples || !py_min || !py_max || !py_avg || !py_above) {
        Py_XDECREF(py_samples);
        Py_XDECREF(py_min);
        Py_XDECREF(py_max);
        Py_XDECREF(py_avg);
        Py_XDECREF(py_above);
        Py_DECREF(dict);
        return NULL;
    }

    /* PyDict_SetItemString increments value refcounts, so we DECREF local refs */
    int status = 0;
    status |= PyDict_SetItemString(dict, "samples", py_samples);
    status |= PyDict_SetItemString(dict, "minimum", py_min);
    status |= PyDict_SetItemString(dict, "maximum", py_max);
    status |= PyDict_SetItemString(dict, "average", py_avg);
    status |= PyDict_SetItemString(dict, "above_average", py_above);

    Py_DECREF(py_samples);
    Py_DECREF(py_min);
    Py_DECREF(py_max);
    Py_DECREF(py_avg);
    Py_DECREF(py_above);

    if (status < 0) {
        Py_DECREF(dict);
        return NULL;
    }

    return dict;
}

/* ============================================================================
 * Method Table, Module Definition, and Initialization Function
 * ============================================================================ */
static PyMethodDef SensorProcessorMethods[] = {
    {"filter_readings", py_filter_readings, METH_VARARGS,
     "Filter sensor readings within [minimum, maximum] inclusive."},
    {"count_outliers", py_count_outliers, METH_VARARGS,
     "Count sensor readings outside [minimum, maximum] inclusive."},
    {"moving_average", py_moving_average, METH_VARARGS,
     "Compute moving average of sensor readings using given window size."},
    {"maximum_difference", py_maximum_difference, METH_VARARGS,
     "Return difference between maximum and minimum sensor readings."},
    {"sensor_summary", py_sensor_summary, METH_VARARGS,
     "Return summary dictionary with samples, minimum, maximum, average, and above_average."},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef sensorprocessormodule = {
    PyModuleDef_HEAD_INIT,
    "sensor_processor",
    "C extension module for fast IoT sensor data filtering and statistical analysis.",
    -1,
    SensorProcessorMethods
};

PyMODINIT_FUNC PyInit_sensor_processor(void) {
    return PyModule_Create(&sensorprocessormodule);
}

from setuptools import Extension, setup

ext = Extension(
    "sensor_processor",
    sources=["sensor_processor.c"],
    extra_compile_args=["-Wall", "-Wextra", "-O2"],
)

setup(
    name="sensor_processor",
    version="1.0.0",
    description="Python C extension for IoT sensor data filtering and analysis",
    ext_modules=[ext],
)

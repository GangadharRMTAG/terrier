---
name: generate-unit-tests
description: Generates unit tests for the specified C++ classes. Use when asked to create new unit tests.
---

Create a suite of unit tests for the provided QObject-derived class using the QTest framework.

Each property of the class must be exercised, and the proper functioning of the toJson and fromJson functions must be verified.

Place all of the unit test code and data files into the test subdirectory.

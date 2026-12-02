---
name: json-to-qobject
description: Converts JSON data into a QObject-derived class. Use when asked to create a new QObject from JSON data.
---

Create a new C++ class derived from QObject based on the contents of the provided JSON file.

Each key in the JSON object must have a corresponding Q_PROPERTY in the class with a getter, setter, and signal that is emitted when the property value changes.

Infer the type of each property from the values in the JSON object.

The class must include a fromJson method that is able to deserialize the object from JSON. The input to this function will be a string containing the JSON to be parsed. This function will return true if the parse was successful, false if it was not.

The class must include a toJson method that serializes the contents to JSON. This function will have no inputs, but will return a string containing the serialized JSON.
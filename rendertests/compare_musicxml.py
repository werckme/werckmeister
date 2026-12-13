#!/usr/bin/env python3
"""
    compares two MusicXML files.
    compares element names, attributes and texts, whitespace between elements is ignored.
"""
import xml.etree.ElementTree as ET


def _text(element) -> str:
    return (element.text or '').strip()


def _compare_elements(expected, actual, path: str) -> None:
    if expected.tag != actual.tag:
        raise RuntimeError(f"{path}: expected element <{expected.tag}> but got <{actual.tag}>")
    if expected.attrib != actual.attrib:
        raise RuntimeError(f"{path}: expected attributes {expected.attrib} but got {actual.attrib}")
    if _text(expected) != _text(actual):
        raise RuntimeError(f"{path}: expected text '{_text(expected)}' but got '{_text(actual)}'")
    expected_children = list(expected)
    actual_children = list(actual)
    counter = {}
    for expected_child, actual_child in zip(expected_children, actual_children):
        counter[expected_child.tag] = counter.get(expected_child.tag, 0) + 1
        child_path = f"{path}/{expected_child.tag}[{counter[expected_child.tag]}]"
        _compare_elements(expected_child, actual_child, child_path)
    if len(expected_children) != len(actual_children):
        raise RuntimeError(f"{path}: expected {len(expected_children)} child elements but got {len(actual_children)}")


def compare(reference_file: str, musicxml_file: str) -> None:
    expected = ET.parse(reference_file).getroot()
    actual = ET.parse(musicxml_file).getroot()
    _compare_elements(expected, actual, f"/{expected.tag}")

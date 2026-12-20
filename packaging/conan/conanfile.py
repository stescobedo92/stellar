# SPDX-License-Identifier: MIT
"""Conan Center builds use the immutable source recorded in conandata.yml."""

import os

from conan import ConanFile
from conan.tools.build import check_min_cppstd
from conan.tools.files import copy, get

required_conan_version = ">=2.0"


class StellarConan(ConanFile):
    name = "stellar"
    license = "MIT"
    description = "Header-only C++23 string, collection and async utilities"
    homepage = "https://github.com/stescobedo92/stellar"
    url = "https://github.com/conan-io/conan-center-index"
    topics = ("cpp23", "header-only", "strings", "coroutines")
    package_type = "header-library"
    settings = "os", "arch", "compiler", "build_type"
    no_copy_source = True

    def validate(self):
        if self.settings.compiler.get_safe("cppstd"):
            check_min_cppstd(self, 23)

    def package_id(self):
        self.info.clear()

    def source(self):
        get(self, **self.conan_data["sources"][str(self.version)], strip_root=True)

    def package(self):
        copy(self, "LICENSE", src=self.source_folder, dst=os.path.join(self.package_folder, "licenses"))
        copy(self, "*.hpp", src=os.path.join(self.source_folder, "include"),
             dst=os.path.join(self.package_folder, "include"))

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "stellar")
        self.cpp_info.set_property("cmake_target_name", "stellar::stellar")
        self.cpp_info.bindirs = []
        self.cpp_info.libdirs = []

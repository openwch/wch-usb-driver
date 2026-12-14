# Configuration file for the Sphinx documentation builder.
#
# For the full list of built-in configuration values, see the documentation:
# https://www.sphinx-doc.org/en/master/usage/configuration.html

import re
import subprocess
from pathlib import Path

# -- Project information -----------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#project-information

project = 'wch-usb-driver'
copyright = '2026, WCH'
author = 'WCH'

# -- General configuration ---------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#general-configuration

extensions = ['sphinx_multiversion']
templates_path = ['_templates']
exclude_patterns = []

# -- Multiversion configuration ----------------------------------------------
# 文档按 git 标签 vX.Y.Z 与 master 分支构建，
# 其他普通分支不进入版本列表。

smv_tag_whitelist = r'^v\d+\.\d+\.\d+$'
smv_branch_whitelist = r'^master$'
smv_remote_whitelist = r'^$'
smv_released_pattern = r'^tags/.*$'
smv_outputdir_format = '{ref.name}'


def _latest_release_tag():
    """返回仓库中最新的发布标签，读取失败时回退到 master。"""
    repo_root = Path(__file__).resolve().parents[2]
    try:
        output = subprocess.check_output(
            ['git', '-C', str(repo_root), 'tag', '--list', 'v*',
             '--sort=-v:refname'],
            text=True,
            stderr=subprocess.DEVNULL,
        )
    except (OSError, subprocess.CalledProcessError):
        return 'master'
    tags = [
        tag for tag in output.split()
        if re.fullmatch(r'v\d+\.\d+\.\d+', tag)
    ]
    return tags[0] if tags else 'master'


smv_latest_version = _latest_release_tag()

# -- Options for HTML output -------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#options-for-html-output

html_theme = 'sphinx_rtd_theme'

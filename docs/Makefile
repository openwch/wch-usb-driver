# Minimal makefile for Sphinx documentation
#

# You can set these variables from the command line, and also
# from the environment for the first two.
SPHINXOPTS         ?=
PYTHON             ?= python
SPHINXBUILD        ?= sphinx-build
SPHINXMULTIVERSION ?= $(PYTHON) -m sphinx_multiversion
SOURCEDIR          = source
BUILDDIR           = build
HTMLBUILDDIR       = $(BUILDDIR)/html

# Put it first so that "make" without argument is like "make help".
help:
	@$(SPHINXBUILD) -M help "$(SOURCEDIR)" "$(BUILDDIR)" $(SPHINXOPTS) $(O)

.PHONY: help html clean Makefile

# Build versioned HTML docs from git tags (vX.Y.Z) and the master branch.
# The root index redirects to master/, and .nojekyll keeps GitHub Pages from
# processing Sphinx's underscore-prefixed directories.
# Fall back to a single-version build when neither is available
# (e.g. an export without git).
html:
	@if git tag --list 2>/dev/null | grep -Eq '^v[0-9]+\.[0-9]+\.[0-9]+$$' || \
		git show-ref --verify --quiet refs/heads/master; then \
		$(SPHINXMULTIVERSION) "$(SOURCEDIR)" "$(HTMLBUILDDIR)" $(SPHINXOPTS) $(O) && \
		cp redirect.html "$(HTMLBUILDDIR)/index.html" && \
		touch "$(HTMLBUILDDIR)/.nojekyll"; \
	else \
		$(SPHINXBUILD) -M html "$(SOURCEDIR)" "$(HTMLBUILDDIR)" $(SPHINXOPTS) $(O); \
	fi

clean:
	@rm -rf "$(BUILDDIR)"

# Catch-all target: route all unknown targets to Sphinx using the new
# "make mode" option.  $(O) is meant as a shortcut for $(SPHINXOPTS).
%: Makefile
	@$(SPHINXBUILD) -M $@ "$(SOURCEDIR)" "$(BUILDDIR)" $(SPHINXOPTS) $(O)

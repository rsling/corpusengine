#!/bin/bash
# filterquery2attr.sh: creates a compiled positional attribute DST_ATTR, a
# copy of SRC_ATTR in which the first token of every hit of a CQL query gets
# a new value.
#
# Usage: filterquery2attr.sh CORPUS SRC_ATTR DST_ATTR < QUERY_FILE
#   QUERY_FILE: lines "STRING<TAB>CQL QUERY"; the hits of the query get the
#               value STRING
#
# Copies the lexicon files CORPPATH/SRC_ATTR.lex* to DST_ATTR, runs
# filterquery2attr, which extends the lexicon and writes the reverse index,
# pipes its text output into mkdtext -g (giga delta text format) and
# removes the temporary files. Adding DST_ATTR to the corpus configuration
# file is left to the user. Runs corpinfo, filterquery2attr and mkdtext from
# the command search path.
set -euo pipefail

if [ $# -ne 3 ]; then
	echo "Usage $0 CORPUS SRC_ATTR DST_ATTR < QUERY_FILE"
	echo "QUERY_FILE has the form of lines containing tab-delimited word string and CQL query"
	exit 1
fi

CORPUS=$1
SRCATTR=$2
DSTATTR=$3
CORPPATH=`corpinfo -p $CORPUS`

for FILE in $CORPPATH/$SRCATTR.lex*; do \
	cp $FILE `echo $FILE | sed "s/$SRCATTR/$DSTATTR/"`; \
done
filterquery2attr $CORPUS $SRCATTR $DSTATTR | mkdtext -g $CORPPATH/$DSTATTR
rm $CORPPATH/${DSTATTR}_tmp.*

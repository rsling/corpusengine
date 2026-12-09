"""Version numbers of Bonito.

version is the Bonito version, returned by every API call as api_version
and compared by the job client with that of a running job server;
manatee_minversion is the oldest Manatee version Bonito works with. The
Makefile (target version.py) writes this file if it is missing.
"""
version = '5.87.9'
manatee_minversion = '2.237'

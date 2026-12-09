#!/usr/bin/perl -w
# Copyright 2007-2013  Pavel Rychly

# Example of the Perl bindings of the Manatee API: prints the first hits of
# a CQL query as KWIC lines.
#
# Usage: corpquery.pl CORPUSNAME QUERY
#   CORPUSNAME  corpus name or path of its corpus configuration file
#   QUERY       CQL query
#
# Output on stdout: for at most $hardcut (15) hits a line
# "#POSITION,REFERENCE LEFT <KWIC> RIGHT" with $context (10) tokens of the
# default attribute on each side; REFERENCE is the value of $refattr
# (doc.file) at the hit.

use manatee;

# Prints one KWIC line: up to $context values of $posattr before position
# $begin, the values from $begin to $end - 1 in angle brackets, and
# $context values from $end on.
sub print_kwic($$$$) {
    my ($posattr, $begin, $end, $context) = @_;
    my $iter = $posattr->textat($begin < $context ? 0 : $begin - $context);
    foreach (0 .. ($begin < $context ? $begin : $context) -1) {
	print $iter->next(), " ";
    }
    print "<";
    foreach (0 .. ($end - $begin) -1) {
	print $iter->next(), " ";
    }
    print "> ";
    foreach (0 .. $context -1) {
	print $iter->next(), " ";
    }
    print "\n";
}

$refattr = 'doc.file';
$context = 10;
$hardcut = 15;
    
# Evaluates $query on corpus $corpname and prints the first $hardcut hits
# with print_kwic, each preceded by "#POSITION" and, if $refattr is set,
# its value at the hit.
sub corp_query($$) {
    my ($corpname, $query) = @_;
    my $corp = new manatee::Corpus ($corpname);
    my $result = $corp->eval_query ($query);

    my $wordattr = $corp->get_attr ('-');
    my $ref;
    if ($refattr) {
        $ref = $corp->get_attr ($refattr);
    }

    my $lines = $hardcut;
    while ($lines-- > 0 && ! $result->end()) {
        my $pos = $result->peek_beg();
	print "#$pos";
        if ($refattr) {
            print ',', $ref->pos2str ($pos);
	}
	print " ";
        print_kwic ($wordattr, $pos, $result->peek_end(), $context);
	$result->next();
    }
}


if ($#ARGV == 1) {
    corp_query ($ARGV[0], $ARGV[1]);
} else {
    print "usage: corpquery.pl CORPUSNAME QUERY\n";
}
    

// Copyright (c) 2000-2008  Pavel Rychly

// Association measures for collocations (bigram statistics). Every measure
// takes the frequency of the pair f_AB, the frequencies f_A and f_B of
// its two members and the corpus size N, and is selected by a one-letter
// code (code2bigram_fun). Logarithms named "log" below are natural.

#ifndef BGRSTAT_HH
#define BGRSTAT_HH

// Signature of an association measure: (f_AB, f_A, f_B, N) -> score.
typedef double bigram_fun (double, double, double, double);

// Returns the measure for the code `c`:
//   t  T-score                 m  MI-score       3  MI^3-score
//   l  log-likelihood          s  minimum sensitivity
//   p  MI * log (f_AB + 1)     r  relative frequency
//   f  f_AB                    F  f_A
//   C  MI * log (1.5 + f_AB per million tokens)
//   D  Dice coefficient * 100  d  logDice        1  5 + log10 (Dice)
// Returns a function that always yields 0 for an unknown code.
bigram_fun* code2bigram_fun (char c);

// String of the codes code2bigram_fun knows (without "F").
extern const char *bgr_known_fun_codes;

// T-score: (f_AB - f_A * f_B / N) / sqrt (f_AB).
double bgr_t_score (double f_AB, double f_A, double f_B, double N);

// MI-score: log2 (f_AB * N / (f_A * f_B)).
double bgr_mi_score (double f_AB, double f_A, double f_B, double N);

// MI^3-score: log2 (f_AB^3 * N / (f_A * f_B)).
double bgr_mi3_score (double f_AB, double f_A, double f_B, double N);

// Log-likelihood (G^2) of the 2x2 contingency table of A and B; the _bf
// variant takes doubles and has the bigram_fun signature.
double bgr_log_likelihood (int f_AB, int f_A, int f_B, int N);
double bgr_log_likelihood_bf (double f_AB, double f_A, double f_B, double N);

// Minimum sensitivity: min (f_AB / f_B, f_AB / f_A); the _bf variant has
// the bigram_fun signature and ignores its last argument.
double bgr_minimum_sensitivity (double f_AB, double f_A, double f_B);
double bgr_minimum_sensitivity_bf (double f_AB, double f_A, double f_B, double);

// Salience: MI-score * log (f_AB + 1).
double bgr_prod_mi_log_freq (double f_AB, double f_A, double f_B, double N);

// Relative frequency: f_AB / f_A * 100.
double bgr_relative_freq (double f_AB, double f_A, double, double);

// logDice: 14 + log2 (2 * f_AB / (f_A + f_B)).
double bgr_log_dice (double f_AB, double f_A, double f_B, double);

#endif

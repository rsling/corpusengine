<concordance-result-options-shuffle class="concordance-result-options-shuffle">
    <external-text text="conc_r_shuffle"></external-text>
    <br>
    <div class="primaryButtons">
        <button type="button" id="btnGoShuffle" class="btn btn-primary" onclick={onShuffleClick}>
            {_("shuffle")}
        </button>
    </div>

    <script>
        this.mixin("feature-child")

        onShuffleClick(){
            this.store.shuffle()
        }
    </script>
</concordance-result-options-shuffle>

<keywords-result-biterms-view class="keywords-result-view">
    <div class="wrapper">
        <div class="mr-10 dividerRight pr-10">
            <ui-switch
                    name="showLineNumbers"
                    label-id="showLineNumbers"
                    disabled={isLoading}
                    riot-value={data.showLineNumbers}
                    tooltip="t_id:kw_r_view_show_line_numbers"
                    on-change={onOptionChange}
                    class="lever-right">
            </ui-switch>
            <ui-switch
                    name="showfrq"
                    label-id="bt.showFrequencies"
                    disabled={isLoading}
                    riot-value={data.showfrq}
                    tooltip="t_id:frequency"
                    on-change={onOptionChange}
                    class="lever-right">
            </ui-switch>
            <ui-switch
                    label-id="showKeyness"
                    name="showkeyness"
                    disabled={isLoading}
                    riot-value={data.showkeyness}
                    tooltip="t_id:kw_bt_r_keyness"
                    on-change={onOptionChange}
                    class="lever-right">
            </ui-switch>
            <ui-switch
                    label-id="bt.showLogDice"
                    name="showlogdice"
                    disabled={isLoading}
                    riot-value={data.showlogdice}
                    tooltip="t_id:kw_bt_r_logdice"
                    on-change={onOptionChange}
                    class="lever-right">
            </ui-switch>
        </div>
    </div>

    <script>
        this.mixin("feature-child")
        this.isLoading = this.store.b_isBgJobLoading
        
        onOptionChange(value, name) {
            this.store.data[name] = !!value
            this.store.updateResultBitermTag()
            this.store.updateUrl()
            this.store.saveUserOptions([name])
        }  
    </script>
</keywords-result-biterms-view>
